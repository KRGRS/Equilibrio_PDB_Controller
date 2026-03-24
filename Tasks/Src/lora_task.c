#include "lora_task.h"
#include "sx127x_hw.h"
#include "sx127x_mod.h"
#include "sx127x_radio.h"
#include "debug_log.h"
#include "cmsis_os2.h"
#include "main.h"
#include <string.h>

extern SPI_HandleTypeDef hspi1;

static sx127x_dev_t lora_dev; 

uint8_t init_lora_module(){
    // configure hardware interface 
    memset(&lora_dev, 0, sizeof(lora_dev)); 
    lora_dev.hw.hspi = &hspi1; 
    lora_dev.hw.nss_port = 0;// TODO with the complicated approach of the MCP 
    lora_dev.hw.nss_pin = 0; 
    lora_dev.hw.rst_port = 0; 
    lora_dev.hw.rst_pin = 0;  
    lora_dev.hw.irq_port = 0; 
    lora_dev.hw.irq_pin = 0; 

    // simple defaults
    lora_dev.packet.freq_hz = 868000000UL;
    lora_dev.packet.sync_word = 0x34;
    lora_dev.packet.preamble_len = 8;
    lora_dev.modem.bandwidth = BW_125KHZ;
    lora_dev.modem.coding_rate = CR_4_5;
    lora_dev.modem.implicit_hdr = 0;
    lora_dev.modem.spreading_factor = 7;
    lora_dev.modem.crc_on = 1;
    lora_dev.modem.symb_timeout = 0x3FF;
    lora_dev.modem.low_datarate_optimize = 0;
    lora_dev.modem.agc_auto_on = 1;
    lora_dev.pa.pa_select = 1;
    lora_dev.pa.max_power = 0;
    lora_dev.pa.output_power = 8;
    lora_dev.ocp.ocp_on = 1;
    lora_dev.ocp.ocp_trim = 0x1B;
    lora_dev.lna.lna_gain = 0; // auto 
    lora_dev.async_tx = false;

    sx127x_status_t st = sx127x_dev_init(&lora_dev); 
    if(st != SX127X_OK){
        LOG_ERROR("sx127x_dev_init failed %d", (int) st); 
        return 1; 
    }

    sx127x_dumpRegisters(&lora_dev.hw);
    
    return 0; 
}

void lora_task_run(){

    if(init_lora_module() != 0){
        LOG_ERROR("Init of Lora Module failed!"); 
        return; 
    }

    uint8_t buf[64]; 
    uint8_t len = 0; 

    sx127x_status_t st = sx127x_radio_prepare_rx(&lora_dev.hw, SX127X_MODE_RXCONT); 
    if(st != SX127X_OK){
        LOG_ERROR("prepare_rx failed %d", (int) st); 
        return; 
    } 

    while(1){
        len = 0; 
        st = sx127x_radio_receive_continuous(&lora_dev.hw, 1000, buf, &len); 

        if(st == SX127X_OK){
            LOG_DEBUG("LORA RX ok len=%u", len); 

            if(len < sizeof(buf)){
                buf[len] = '\0'; 
                LOG_INFO("LORA RX msg: %s", (char *)buf); 
            }
        }else if(st == SX127X_ERR_TIMEOUT){
            LOG_WARN("LORA RX failed / timeout"); 
        }else{
            LOG_ERROR("LORA RX failed %d", (int) st); 
        }
    }
}; 