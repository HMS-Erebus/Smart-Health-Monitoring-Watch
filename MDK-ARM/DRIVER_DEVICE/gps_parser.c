/* gps_parser.c - 完整代码 */
#include "gps_parser.h"
#include "string.h"
#include "ctype.h"
#include "stdlib.h"

/* 双缓冲 */
static NMEA_Frame frames[2];
static volatile uint8_t active_buf = 0;
static volatile uint8_t ready_flag = 0;
float latitude=0;
float longitude=0;
char valid=0;
/* 状态机 */
typedef enum {
    STATE_WAIT_START,
    STATE_RECEIVING,
    STATE_CHECKSUM_1,
    STATE_CHECKSUM_2
} ParseState;

static ParseState state = STATE_WAIT_START;


static float ddm_to_decimal(const char *ddm_str, int degree_digits) {
    if(!ddm_str || strlen(ddm_str) < degree_digits) return 0.0f;
    
    char degree_part[degree_digits + 1];
    strncpy(degree_part, ddm_str, degree_digits);
    degree_part[degree_digits] = '\0';
    
    float degrees = atof(degree_part);
    float minutes = atof(ddm_str + degree_digits);
    
    return degrees + minutes / 60.0f;
}


/* GPGLL解析函数 */
//这里原来解析RMC 现在改为解析GPGLL
static void ParseRMC(NMEA_Frame *frame) {
    char *ptr = frame->data;
    uint8_t field = 0;
    char temp[16];
    
    // 跳过$GPGLL,
    while(*ptr && *ptr != ',') ptr++;
    if(*ptr) ptr++;

    while(*ptr && field < 7) { // 只处理前7个关键字段
        char *start = ptr;
        while(*ptr && *ptr != ',') ptr++;
        
        size_t len = ptr - start;
        if(len > 15) len = 15;
        strncpy(temp, start, len);
        temp[len] = '\0';

        // 关键修改：字段索引从0开始
        switch(field) {
            case 0: // 纬度值（字段0）
                frame->rmc.latitude = ddm_to_decimal(temp, 2);
                latitude = frame->rmc.latitude;
                break;
            case 1: // 纬度方向（字段1）
                if (*temp == 'S') latitude *= -1;
                frame->rmc.latitude = latitude;
                break;
            case 2: // 经度值（字段2）
                frame->rmc.longitude = ddm_to_decimal(temp, 3);
                longitude = frame->rmc.longitude;
                break;
            case 3: // 经度方向（字段3）
                if (*temp == 'W') longitude *= -1;
                frame->rmc.longitude = longitude;
                break;
            case 5: // 有效性（字段5）
                valid = (*temp == 'A');
                break;
        }

        if(*ptr == ',') {
            ptr++;
            field++;
        } else {
            break;
        }
    }
}

void GPS_Init(void) {
    memset((void*)frames, 0, sizeof(frames));
}

static uint8_t hex_to_num(uint8_t c) {
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'A' && c <= 'F') return 10 + c - 'A';
    if(c >= 'a' && c <= 'f') return 10 + c - 'a';
    return 0;
}

void GPS_RxCallback(uint8_t ch) {
    static uint8_t pos = 0;
    static uint8_t calc_checksum = 0;
    static uint32_t last_rx_time = 0;
    
    NMEA_Frame *current = &frames[active_buf];
    
    // 超时重置（30ms无数据）
    if(HAL_GetTick() - last_rx_time > 30) {
        state = STATE_WAIT_START;
        pos = 0;
    }
    last_rx_time = HAL_GetTick();

    // 过滤非法字符
    if(state != STATE_WAIT_START && !strchr(VALID_CHARS, ch)) {
        state = STATE_WAIT_START;
        pos = 0;
        return;
    }

    switch(state) {
    case STATE_WAIT_START:
        if(ch == '$') {
            current->length = 0;
            current->checksum_valid = 0;
            current->is_rmc = 0;
            pos = 0;
            calc_checksum = 0;
            current->data[pos++] = ch;
            state = STATE_RECEIVING;
        }
        break;
        
    case STATE_RECEIVING:
        if(ch == '*' && pos < RAW_BUF_SIZE-3) {
            current->data[pos++] = ch;
            state = STATE_CHECKSUM_1;
            
            // 检测RMC头
            if(pos >= 6 && strncmp(&current->data[1], "GPGLL",5) == 0) {
                current->is_rmc = 1;
            }
        } else if(pos >= RAW_BUF_SIZE-1) {
            state = STATE_WAIT_START;
        } else {
            current->data[pos++] = ch;
            if(ch != '$' && ch != '*') {
                calc_checksum ^= ch;
            }
        }
        break;
        
    case STATE_CHECKSUM_1:
        current->data[pos++] = ch;
        state = STATE_CHECKSUM_2;
        break;
        
    case STATE_CHECKSUM_2:
        current->data[pos++] = ch;
        current->data[pos] = '\0';
        
        uint8_t recv_checksum = (hex_to_num(current->data[pos-2]) << 4) | 
                               hex_to_num(current->data[pos-1]);
        current->checksum_valid = (calc_checksum == recv_checksum);
        current->length = pos;
        
        if(current->checksum_valid && current->is_rmc) {
            ParseRMC(current);
        }
        
        if(current->checksum_valid) {
            __disable_irq();
            ready_flag = 1;
            active_buf ^= 1;
            __enable_irq();
        }
        
        state = STATE_WAIT_START;
        break;
    }
}

uint8_t GPS_GetFrame(NMEA_Frame *frame) {
    if(ready_flag) {
        __disable_irq();
        *frame = frames[active_buf ^ 1];
        ready_flag = 0;
        __enable_irq();
        return 1;
    }
    return 0;
}


