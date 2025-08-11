#include "key.h"

#define KEY_UP_PIN     GPIO_PIN_6
#define KEY_ENTER_PIN  GPIO_PIN_7
#define KEY_DOWN_PIN   GPIO_PIN_8
#define KEY_PORT       GPIOE

void KEY_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOE_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = KEY_UP_PIN | KEY_ENTER_PIN | KEY_DOWN_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY_PORT, &GPIO_InitStruct);
}

KeyState KEY_Scan(void) {
    static uint32_t last_tick = 0;
    static KeyState last_state = KEY_NONE;  // 新增状态记忆
    static KeyState debounce_state = KEY_NONE;
    
    // 未到采样时间返回空
    if (HAL_GetTick() - last_tick < 20) return KEY_NONE;
    
    // 读取当前状态
    KeyState current_state = KEY_NONE;
    if (HAL_GPIO_ReadPin(KEY_PORT, KEY_UP_PIN) == GPIO_PIN_RESET) {
        current_state = KEY_UP;
    } else if (HAL_GPIO_ReadPin(KEY_PORT, KEY_DOWN_PIN) == GPIO_PIN_RESET) {
        current_state = KEY_DOWN;
    } else if (HAL_GPIO_ReadPin(KEY_PORT, KEY_ENTER_PIN) == GPIO_PIN_RESET) {
        current_state = KEY_ENTER;
    }

    // 状态变化时开始防抖计时
    if (current_state != debounce_state) {
        debounce_state = current_state;
        last_tick = HAL_GetTick();
        return KEY_NONE;
    }

    // 稳定后仅当状态有效时返回
    last_tick = HAL_GetTick();
    return (current_state == last_state) ? KEY_NONE : (last_state = current_state);
}