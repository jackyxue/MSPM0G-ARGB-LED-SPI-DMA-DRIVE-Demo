#include "ti_msp_dl_config.h"
#include "ws2812.h"

// 引用外部定義的緩衝區
extern uint8_t gLEDBuffer[];

void Push_LED_Data_via_DMA(void) {
    while (DL_SPI_isBusy(SPI_0_INST)); 
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_clearInterruptStatus(DMA, (1 << DMA_CH0_CHAN_ID));
    
    DL_DMA_Config gDMA_Config = {
        .trigger = SPI_0_INST_DMA_TRIGGER, 
        .triggerType = DL_DMA_TRIGGER_TYPE_EXTERNAL,
        .transferMode = DL_DMA_SINGLE_TRANSFER_MODE, 
        .extendedMode = DL_DMA_NORMAL_MODE,
        .srcWidth = DL_DMA_WIDTH_BYTE, 
        .destWidth = DL_DMA_WIDTH_BYTE,
        .srcIncrement = DL_DMA_ADDR_INCREMENT, 
        .destIncrement = DL_DMA_ADDR_UNCHANGED 
    };
    DL_DMA_initChannel(DMA, DMA_CH0_CHAN_ID, &gDMA_Config);
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gLEDBuffer[0]);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)(&SPI_0_INST->TXDATA));
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, (LED_NUM * BITS_PER_LED) + RESET_BYTES);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
}