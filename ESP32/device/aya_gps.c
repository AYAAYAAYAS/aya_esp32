#include "aya_gps.h"
#include "esp_timer.h"          // 用于获取高精度时间戳

// 地球半径（米）
#define EARTH_RADIUS 6371000.0

static double s_filtered_lat = 0;
static double s_filtered_lon = 0;
static int s_static_counter = 0;
static gps_data_t s_gps_data = {0};
static motion_state_t s_last_motion = MOTION_STATIC;
static SemaphoreHandle_t s_data_mutex = NULL;

// 上一次有效的位置和时间（用于计算移动速度）
static double s_prev_lat = 0;
static double s_prev_lon = 0;
static int64_t s_prev_time_us = 0;          // 微秒时间戳

// 函数声明
static void parse_gnrmc(char *line, gps_data_t *data);
static void gps_read_task(void *pvParameters);
static double haversine_distance(double lat1, double lon1, double lat2, double lon2);

void gps_init(int baud_rate)
{
    uart_config_t uart_config = {
        .baud_rate = baud_rate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(gps_uart_num, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(gps_uart_num, gps_tx_pin, gps_rx_pin,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(gps_uart_num, GPS_UART_BUFFER_SIZE,
                                        GPS_UART_BUFFER_SIZE, 10, NULL, 0));
    s_data_mutex = xSemaphoreCreateMutex();
}

void gps_start_task(void)
{
    xTaskCreate(gps_read_task, "gps_read", 4096, NULL, 5, NULL);
}

/**
 * @brief 解析 GNRMC 语句
 */
static void parse_gnrmc(char *line, gps_data_t *data)
{
    char *ptr = line;
    int field = 0;
    char temp[20];
    int i = 0;
    int tmp_year;

    while (*ptr != '\0' && field <= 12)
    {
        if (*ptr == ',' || *ptr == '*')
        {
            temp[i] = '\0';

            switch (field)
            {
            case 1: // UTC时间 hhmmss.sss
                if (strlen(temp) >= 6)
                {
                    data->hour = (temp[0] - '0') * 10 + (temp[1] - '0');
                    data->minute = (temp[2] - '0') * 10 + (temp[3] - '0');
                    data->second = (temp[4] - '0') * 10 + (temp[5] - '0');
                }
                break;
            case 2: // 定位状态 A=有效，V=无效
                data->valid = (temp[0] == 'A') ? 1 : 0;
                break;
            case 3: // 纬度 ddmm.mmmm
                if (strlen(temp) > 0)
                {
                    double raw_lat = atof(temp);
                    int degrees = (int)(raw_lat / 100);
                    double minutes = raw_lat - degrees * 100;
                    data->latitude = degrees + minutes / 60.0;
                }
                break;
            case 4: // 北纬/南纬 N/S
                data->ns_indicator = temp[0];
                break;
            case 5: // 经度 dddmm.mmmm
                if (strlen(temp) > 0)
                {
                    double raw_lon = atof(temp);
                    int degrees = (int)(raw_lon / 100);
                    double minutes = raw_lon - degrees * 100;
                    data->longitude = degrees + minutes / 60.0;
                }
                break;
            case 6: // 东经/西经 E/W
                data->ew_indicator = temp[0];
                break;
            case 7: // 地面速率（节）
                data->speed = atof(temp);   // 原始速度暂存，后续会融合
                break;
            case 9: // 日期 ddmmyy
                if (strlen(temp) >= 6)
                {
                    data->day = (temp[0] - '0') * 10 + (temp[1] - '0');
                    data->month = (temp[2] - '0') * 10 + (temp[3] - '0');
                    tmp_year = (temp[4] - '0') * 10 + (temp[5] - '0');
                    data->year = 2000 + tmp_year;
                }
                break;
            }
            field++;
            i = 0;
        }
        else
        {
            temp[i++] = *ptr;
        }
        ptr++;
    }
}

/**
 * @brief 计算两点间的球面距离（米）
 */
static double haversine_distance(double lat1, double lon1, double lat2, double lon2)
{
    double dlat = (lat2 - lat1) * M_PI / 180.0;
    double dlon = (lon2 - lon1) * M_PI / 180.0;
    double a = sin(dlat / 2) * sin(dlat / 2) +
               cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) *
               sin(dlon / 2) * sin(dlon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return EARTH_RADIUS * c;
}

/**
 * @brief 对GPS数据进行处理：低通滤波 + 速度融合 + 静止判断
 */
static void gps_process_data(gps_data_t *new_data)
{
    if (!new_data->valid)
        return;

    // 1. 低通滤波经纬度
    if (s_filtered_lat == 0 && s_filtered_lon == 0)
    {
        s_filtered_lat = new_data->latitude;
        s_filtered_lon = new_data->longitude;
    }

    s_filtered_lat = GPS_FILTER_ALPHA * new_data->latitude +
                     (1.0f - GPS_FILTER_ALPHA) * s_filtered_lat;
    s_filtered_lon = GPS_FILTER_ALPHA * new_data->longitude +
                     (1.0f - GPS_FILTER_ALPHA) * s_filtered_lon;

    // 保存滤波后的经纬度
    new_data->latitude = s_filtered_lat;
    new_data->longitude = s_filtered_lon;

    // 2. 计算基于位置变化的速度（节）
    float speed_from_pos = 0.0f;
    int64_t now_us = esp_timer_get_time();   // 当前时间戳（微秒）

    // 如果存在上一次有效位置且时间差合理（0.5秒 ~ 10秒）
    if (s_prev_lat != 0 && s_prev_lon != 0 && s_prev_time_us != 0)
    {
        double dt_s = (now_us - s_prev_time_us) / 1000000.0;
        if (dt_s >= 0.5 && dt_s <= 10.0)
        {
            double distance_m = haversine_distance(s_prev_lat, s_prev_lon,
                                                    s_filtered_lat, s_filtered_lon);
            double speed_mps = distance_m / dt_s;          // 米/秒
            speed_from_pos = speed_mps * 1.94384;          // 转换为节 (1 m/s = 1.94384 节)
        }
    }

    // 3. 速度融合
    float raw_speed = new_data->speed;                     // 原始速度（节）
    float fused_speed;

    if (speed_from_pos > 0 && raw_speed > 0)
    {
        // 两者均有效，加权融合
        fused_speed = GPS_FUSION_WEIGHT * raw_speed +
                      (1.0f - GPS_FUSION_WEIGHT) * speed_from_pos;
    }
    else if (speed_from_pos > 0)
    {
        // 只有位置速度有效（可能原始速度短暂无效）
        fused_speed = speed_from_pos;
    }
    else
    {
        // 只有原始速度有效或两者都无效
        fused_speed = raw_speed;
    }

    // 4. 静止判断（基于融合速度）
    if (fused_speed < GPS_SPEED_STATIC_THRESHOLD)
    {
        s_static_counter++;
        if (s_static_counter >= GPS_STATIC_COUNT_THRESHOLD)
        {
            fused_speed = 0;               // 确认为静止
        }
    }
    else
    {
        s_static_counter = 0;               // 移动状态，计数器清零
    }

    // 将融合速度写回
    new_data->speed = fused_speed;

    // 5. 更新上一次有效位置和时间（仅当速度有效或经纬度变化明显）
    //    这里简单更新为当前滤波后的位置和时间
    s_prev_lat = s_filtered_lat;
    s_prev_lon = s_filtered_lon;
    s_prev_time_us = now_us;
}

/**
 * @brief GPS读取任务
 */
static void gps_read_task(void *pvParameters)
{
    uint8_t *line_buffer = malloc(GPS_LINE_BUFFER_SIZE);
    uint8_t *data = malloc(GPS_UART_BUFFER_SIZE);
    gps_data_t new_data = {0};

    while (1)
    {
        int len = uart_read_bytes(gps_uart_num, data, GPS_UART_BUFFER_SIZE,
                                  pdMS_TO_TICKS(100));
        if (len > 0)
        {
            data[len] = '\0';
            char *start = strstr((char *)data, "$GNRMC");
            if (start)
            {
                char *end = strchr(start, '\n');
                if (end)
                {
                    int line_len = end - start;
                    if (line_len < GPS_LINE_BUFFER_SIZE)
                    {
                        memcpy(line_buffer, start, line_len);
                        line_buffer[line_len] = '\0';
                        parse_gnrmc((char *)line_buffer, &new_data);
                        gps_process_data(&new_data);
                        if (s_data_mutex)
                        {
                            xSemaphoreTake(s_data_mutex, portMAX_DELAY);
                            memcpy(&s_gps_data, &new_data, sizeof(gps_data_t));
                            xSemaphoreGive(s_data_mutex);
                        }
                    }
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    free(line_buffer);
    free(data);
    vTaskDelete(NULL);
}

/**
 * @brief 获取最新GPS数据
 */
bool gps_get_data(gps_data_t *out_data)
{
    if (!out_data)
        return false;
    if (!s_data_mutex)
        return false;

    xSemaphoreTake(s_data_mutex, portMAX_DELAY);
    memcpy(out_data, &s_gps_data, sizeof(gps_data_t));
    xSemaphoreGive(s_data_mutex);

    return (out_data->valid != 0);
}

/**
 * @brief 获取运动状态（基于融合速度）
 */
motion_state_t gps_get_motion_state(void)
{
    if (!s_data_mutex)
        return MOTION_STATIC;

    motion_state_t state;
    xSemaphoreTake(s_data_mutex, portMAX_DELAY);

    if (s_gps_data.valid &&
        s_gps_data.speed >= GPS_SPEED_STATIC_THRESHOLD)
    {
        state = MOTION_MOVING;
    }
    else
    {
        state = MOTION_STATIC;
    }

    xSemaphoreGive(s_data_mutex);
    return state;
}

/**
 * @brief 检查运动状态是否变化
 */
bool gps_motion_state_changed(motion_state_t *out_state)
{
    motion_state_t current = gps_get_motion_state();
    if (out_state)
        *out_state = current;

    bool changed = (current != s_last_motion);
    s_last_motion = current;
    return changed;
}