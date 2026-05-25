#include "sx127x_radio.h"
#include "debug_log.h"
#include "sx127x_hw.h"
#include <stdio.h>

// Helper macros
#define LONG_RANGE_MODE_BIT (1U << 7)
#define MODE_MASK 0x07

sx127x_status_t sx127x_radio_init(sx127x_hw_t *hw)
{

    if (!hw)
        return SX127X_ERR_ARG;

    // reset device
    sx127x_hw_init(hw);
    sx127x_hw_reset(hw);

    // check version
    uint8_t ver = 0;
    sx127x_status_t st = sx127x_reg_read(hw, REG_VERSION, &ver);
    if (st != SX127X_OK)
        return st;
    if (ver != 0x12)
        return SX127X_ERR_VERSION;

    // Enter LoRa sleep (set long range bit and mode=0)
    uint8_t op;
    st = sx127x_reg_read(hw, REG_OP_MODE, &op);
    if (st != SX127X_OK)
        return st;
    op &= ~MODE_MASK;
    op |= LONG_RANGE_MODE_BIT;
    st = sx127x_reg_write(hw, REG_OP_MODE, op);
    if (st != SX127X_OK)
        return st;

    // default FIFO base addresses
    st = sx127x_reg_write(hw, REG_FIFO_RX_BASE_ADDR, 0x00);
    if (st != SX127X_OK)
        return st;
    st = sx127x_reg_write(hw, REG_FIFO_TX_BASE_ADDR, 0x00);
    if (st != SX127X_OK)
        return st;

    // enter standby
    return sx127x_radio_set_mode(hw, SX127X_MODE_STDBY);
}

sx127x_status_t sx127x_radio_whoami(sx127x_hw_t *hw)
{
    if (!hw)
        return SX127X_ERR_ARG;

    uint8_t v;
    sx127x_status_t st = sx127x_reg_read(hw, REG_VERSION, &v);
    if (st != SX127X_OK)
        return st;

    return (v == 0x12) ? SX127X_OK : SX127X_ERR_VERSION;
}

sx127x_status_t sx127x_radio_set_mode(sx127x_hw_t *hw, sx127x_mode_t mode)
{
    if (!hw)
        return SX127X_ERR_ARG;

    uint8_t op;
    sx127x_status_t st = sx127x_reg_read(hw, REG_OP_MODE, &op);
    if (st != SX127X_OK)
        return st;

    op &= 0xF8;
    op |= ((uint8_t)mode & MODE_MASK);
    return sx127x_reg_write(hw, REG_OP_MODE, op);
}

// Convert frequency Hz to FRF register value and write 3 bytes
sx127x_status_t sx127x_radio_set_frequency(sx127x_hw_t *hw, uint32_t freq_hz)
{
    if (!hw)
        return SX127X_ERR_ARG;

    /* FRF = freq * (2^19) / 32e6 */
    uint64_t frf = ((uint64_t)freq_hz << 19) / 32000000ULL;
    sx127x_status_t st = sx127x_reg_write(hw, REG_FR_MSB, (uint8_t)(frf >> 16));

    if (st != SX127X_OK)
        return st;
    st = sx127x_reg_write(hw, REG_FR_MID, (uint8_t)(frf >> 8));

    if (st != SX127X_OK)
        return st;
    return sx127x_reg_write(hw, REG_FR_LSB, (uint8_t)frf);
}

sx127x_status_t sx127x_radio_set_pa(sx127x_hw_t *hw, const sx127x_pa_cfg_t *pa)
{
    if (!hw || !pa)
        return SX127X_ERR_ARG;

    uint8_t v = 0;
    v |= ((pa->pa_select & 0x1) << 7);
    v |= ((pa->max_power & 0x7) << 4);
    v |= ((pa->output_power & 0x0F) << 0);
    return sx127x_reg_write(hw, REG_PA_CONFIG, v);
}

sx127x_status_t sx127x_radio_set_ocp(sx127x_hw_t *hw, const sx127x_ocp_t *ocp)
{
    if (!hw || !ocp)
        return SX127X_ERR_ARG;

    uint8_t v = 0;
    v |= ((ocp->ocp_on & 0x1) << 5);
    v |= (ocp->ocp_trim & 0x1F);
    return sx127x_reg_write(hw, REG_OCP, v);
}

sx127x_status_t sx127x_radio_set_lna(sx127x_hw_t *hw, const sx127x_lna_t *lna)
{
    if (!hw || !lna)
        return SX127X_ERR_ARG;

    // uint8_t v = 0;
    /*v |= ((lna->lna_gain & 0x7) << 5);
    v |= ((lna->lna_boost_lf & 0x3) << 3);
    v |= ((lna->lna_boost_hf & 0x7) << 0);
    return sx127x_reg_write(hw, REG_LNA, v);*/
    return sx127x_reg_write(
        hw, REG_LNA, 0x23); // just defaulting the value because it worked during debugging...
}

sx127x_status_t sx127x_radio_config_modem(sx127x_hw_t *hw, const sx127x_lora_modem_t *m)
{
    if (!hw || !m)
        return SX127X_ERR_ARG;

    uint8_t cfg1 = 0;
    cfg1 |= ((m->bandwidth & 0x0F) << 4);
    cfg1 |= ((m->coding_rate & 0x07) << 1);
    cfg1 |= (m->implicit_hdr & 0x01);
    sx127x_status_t st = sx127x_reg_write(hw, REG_MODEM_CONFIG_1, cfg1);
    if (st != SX127X_OK)
        return st;

    uint8_t cfg2 = 0;
    cfg2 |= ((m->spreading_factor & 0x0F) << 4);
    // bit3: txContinuousMode (not used here, keep 0)
    cfg2 |= ((m->crc_on & 0x01) << 2);
    // upper two bits of symbTimeout go into bits [1:0]
    cfg2 |= (uint8_t)((m->symb_timeout >> 8) & 0x03);
    st = sx127x_reg_write(hw, REG_MODEM_CONFIG_2, cfg2);
    if (st != SX127X_OK)
        return st;

    // write symb timeout lsb
    st = sx127x_reg_write(hw, REG_SYMB_TIMEOUT_LSB, (uint8_t)(m->symb_timeout & 0xFF));
    if (st != SX127X_OK)
        return st;

    uint8_t cfg3 = 0;
    cfg3 |= ((m->low_datarate_optimize & 0x01) << 3);
    cfg3 |= ((m->agc_auto_on & 0x01) << 2);
    return sx127x_reg_write(hw, REG_MODEM_CONFIG_3, cfg3);
}

sx127x_status_t sx127x_radio_config_packet(sx127x_hw_t *hw, const sx127x_packet_cfg_t *p)
{
    if (!hw || !p)
        return SX127X_ERR_ARG;

    sx127x_status_t st;
    st = sx127x_reg_write(hw, REG_SYNC_WORD, p->sync_word);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_PREAMBLE_MSB, (uint8_t)(p->preamble_len >> 8));
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_PREAMBLE_LSB, (uint8_t)(p->preamble_len & 0xFF));
    if (st != SX127X_OK)
        return st;

    if (p->invert_iq)
    {
        st = sx127x_reg_write(hw, REG_INVERTIQ, 0x66);
        if (st != SX127X_OK)
            return st;

        st = sx127x_reg_write(hw, REG_INVERTIQ2, 0x19);
    }
    else
    {
        st = sx127x_reg_write(hw, REG_INVERTIQ, 0x27);
        if (st != SX127X_OK)
            return st;

        st = sx127x_reg_write(hw, REG_INVERTIQ2, 0x1D);
    }
    return st;
}

sx127x_status_t sx127x_radio_set_fifo_base(sx127x_hw_t *hw, uint8_t tx_base, uint8_t rx_base)
{
    if (!hw)
        return SX127X_ERR_ARG;

    sx127x_status_t st = sx127x_reg_write(hw, REG_FIFO_TX_BASE_ADDR, tx_base);
    if (st != SX127X_OK)
        return st;
    return sx127x_reg_write(hw, REG_FIFO_RX_BASE_ADDR, rx_base);
}

sx127x_status_t sx127x_radio_begin_packet(sx127x_hw_t *hw)
{
    if (!hw)
        return SX127X_ERR_ARG;

    sx127x_status_t st = sx127x_radio_set_mode(hw, SX127X_MODE_STDBY);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_IRQ_FLAGS, 0xFF);
    if (st != SX127X_OK)
        return st;

    uint8_t tx_base = 0;
    st = sx127x_reg_write(hw, REG_FIFO_TX_BASE_ADDR, tx_base);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_FIFO_ADDR_PTR, tx_base);
    if (st != SX127X_OK)
        return st;

    return sx127x_reg_write(hw, REG_PAYLOAD_LENGTH, 0);
}

sx127x_status_t sx127x_radio_write_fifo(sx127x_hw_t *hw, const uint8_t *data, size_t len)
{
    if (!hw || (!data && len))
        return SX127X_ERR_ARG;
    if (len == 0)
    {
        return sx127x_reg_write(hw, REG_PAYLOAD_LENGTH, 0x00);
    }

    sx127x_status_t st = sx127x_reg_write_burst(hw, REG_FIFO, data, len);
    if (st != SX127X_OK)
        return st;

    return sx127x_reg_write(hw, REG_PAYLOAD_LENGTH, (uint8_t)len);
}

sx127x_status_t sx127x_radio_end_packet(sx127x_hw_t *hw, bool async)
{
    if (!hw)
        return SX127X_ERR_ARG;

    uint8_t op;
    sx127x_status_t st = sx127x_reg_read(hw, REG_OP_MODE, &op);
    if (st != SX127X_OK)
        return st;

    op &= ~MODE_MASK;
    op |= LONG_RANGE_MODE_BIT | SX127X_MODE_TX;

    st = sx127x_reg_write(hw, REG_OP_MODE, op);
    if (st != SX127X_OK)
        return st;

    if (async)
        return SX127X_OK;

    // blocking wait for TX done or timeout
    uint32_t start = hw->get_tick_ms();
    while (1)
    {
        uint8_t irq;
        st = sx127x_reg_read(hw, REG_IRQ_FLAGS, &irq);
        if (st != SX127X_OK)
            return st;

        if (irq & 0x08)
            break; // TX Done mask bit3

        if ((hw->get_tick_ms() - start) > 5000)
        {
            sx127x_reg_write(hw, REG_IRQ_FLAGS, 0xFF);
            sx127x_radio_set_mode(hw, SX127X_MODE_STDBY);
            return SX127X_ERR_TIMEOUT;
        }

        hw->delay_ms(1);
    }

    sx127x_reg_write(hw, REG_IRQ_FLAGS, 0x08);
    return sx127x_radio_set_mode(hw, SX127X_MODE_STDBY);
}

sx127x_status_t sx127x_radio_prepare_rx(sx127x_hw_t *hw, sx127x_mode_t rx_mode)
{
    if (!hw)
        return SX127X_ERR_ARG;
    if (!(rx_mode == SX127X_MODE_RXSINGLE || rx_mode == SX127X_MODE_RXCONT))
        return SX127X_ERR_ARG;

    uint8_t base;
    sx127x_status_t st = sx127x_reg_read(hw, REG_FIFO_RX_BASE_ADDR, &base);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_FIFO_ADDR_PTR, base);
    if (st != SX127X_OK)
        return st;

    // clear flags
    st = sx127x_reg_write(hw, REG_IRQ_FLAGS, 0xFF);
    if (st != SX127X_OK)
        return st;

    return sx127x_radio_set_mode(hw, rx_mode);
}

sx127x_status_t sx127x_radio_receive_continuous(sx127x_hw_t *hw, uint32_t timeout_ms, uint8_t *out,
                                                uint8_t *out_len)
{
    if (!hw || !out || !out_len)
        return SX127X_ERR_ARG;

    uint32_t start = hw->get_tick_ms();

    while (1)
    {
        uint8_t irq = 0;
        sx127x_status_t st = sx127x_reg_read(hw, REG_IRQ_FLAGS, &irq);
        if (st != SX127X_OK)
            return st;

        if (irq != 0x00)
        {
            //LOG_HR("RX_IRQ=0x%02X", irq);
        }

        // CRC error
        if (irq & 0x20)
        {
            LOG_HR("RX CRC error");
            sx127x_reg_write(hw, REG_IRQ_FLAGS, 0x20);
        }

        // RxDone
        if (irq & 0x40)
        {
            //LOG_HR("RX done IRQ");

            uint8_t nb = 0;
            uint8_t fifo_ptr = 0;
            uint8_t cur = 0, ptr = 0, pl = 0, irq_after = 0;

            st = sx127x_reg_read(hw, REG_RX_NB_BYTES, &nb);
            if (st != SX127X_OK)
                return st;

            st = sx127x_reg_read(hw, REG_FIFO_RX_CURRENT_ADDR, &fifo_ptr);
            if (st != SX127X_OK)
                return st;

            st = sx127x_reg_write(hw, REG_FIFO_ADDR_PTR, fifo_ptr);
            if (st != SX127X_OK)
                return st;

            st = sx127x_reg_read_burst(hw, REG_FIFO, out, nb);
            if (st != SX127X_OK)
                return st;

            *out_len = nb;

            // optional debug dump
            sx127x_reg_read(hw, REG_IRQ_FLAGS, &irq_after);
            sx127x_reg_read(hw, REG_FIFO_RX_CURRENT_ADDR, &cur);
            sx127x_reg_read(hw, REG_FIFO_ADDR_PTR, &ptr);
            sx127x_reg_read(hw, REG_PAYLOAD_LENGTH, &pl);

            //LOG_HR("RX state: IRQ=0x%02X RX_NB=%u RX_CUR=0x%02X FIFO_PTR=0x%02X PAYLOAD_LEN=0x%02X",
            //       irq_after, nb, cur, ptr, pl);

            // clear RxDone + ValidHeader + CRC error if present
            sx127x_reg_write(hw, REG_IRQ_FLAGS, 0x70);

            return SX127X_OK;
        }

        uint32_t dt = hw->get_tick_ms() - start;
        if (dt > timeout_ms)
        {
            return SX127X_ERR_TIMEOUT;
        }

        hw->delay_ms(1);
    }
}

sx127x_status_t sx127x_radio_receive_single(sx127x_hw_t *hw, uint32_t timeout_ms, uint8_t *out,
                                            uint8_t *out_len)
{
    if (!hw || !out || !out_len)
        return SX127X_ERR_ARG;

    uint32_t start = hw->get_tick_ms();
    uint32_t dt;

    while (1)
    {
        uint8_t irq;
        sx127x_status_t st = sx127x_reg_read(hw, REG_IRQ_FLAGS, &irq);
        if (st != SX127X_OK)
            return st;

        if (irq != 0x00)
        {
            LOG_HR("RX_IRQ=0x%02X", irq);
        }

        if (irq & 0x80)
        {
            // clear the IRQ flags
            LOG_HR("RX timeout after %lu ms", (unsigned long)dt);
            sx127x_reg_write(hw, REG_IRQ_FLAGS, 0x80);
            return SX127X_ERR_TIMEOUT; // Rx timeout
        }
        if (irq & 0x40)
        {
            LOG_HR("RX done IRQ");
            break; // Rx done
        }

        dt = hw->get_tick_ms() - start;

        if (dt > timeout_ms)
        {
            LOG_HR("RX timeout after %lu ms", (unsigned long)dt);
            return SX127X_ERR_TIMEOUT;
        }
        hw->delay_ms(1);
    }

    // clear Flags
    sx127x_reg_write(hw, REG_IRQ_FLAGS, 0xFF);

    // parse packet
    uint8_t nb = 0;
    sx127x_status_t st = sx127x_reg_read(hw, REG_RX_NB_BYTES, &nb);
    if (st != SX127X_OK)
        return st;

    uint8_t irq = 0, cur = 0, ptr = 0, pl = 0;

    sx127x_reg_read(hw, REG_IRQ_FLAGS, &irq);
    sx127x_reg_read(hw, REG_RX_NB_BYTES, &nb);
    sx127x_reg_read(hw, REG_FIFO_RX_CURRENT_ADDR, &cur);
    sx127x_reg_read(hw, REG_FIFO_ADDR_PTR, &ptr);
    sx127x_reg_read(hw, REG_PAYLOAD_LENGTH, &pl);

    LOG_HR("RX state: IRQ=0x%02X RX_NB=%u RX_CUR=0x%02X FIFO_PTR=0x%02X PAYLOAD_LEN=0x%02X", irq,
           nb, cur, ptr, pl);

    uint8_t fifo_ptr;
    st = sx127x_reg_read(hw, REG_FIFO_RX_CURRENT_ADDR, &fifo_ptr);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_write(hw, REG_FIFO_ADDR_PTR, fifo_ptr);
    if (st != SX127X_OK)
        return st;

    st = sx127x_reg_read_burst(hw, REG_FIFO, out, nb);
    if (st != SX127X_OK)
        return st;

    *out_len = nb;
    sx127x_reg_write(hw, REG_IRQ_FLAGS, 0x40); // clear RxDone
    return SX127X_OK;
}

bool sx127x_radio_is_transmitting(sx127x_hw_t *hw)
{
    if (!hw)
        return false;

    uint8_t op;
    if (sx127x_reg_read(hw, REG_OP_MODE, &op) != SX127X_OK)
        return false;
    return ((op & MODE_MASK) == SX127X_MODE_TX);
}

sx127x_status_t sx127x_dumpRegisters(sx127x_hw_t *dev)
{
    uint8_t v;
    sx127x_status_t ret = SX127X_OK;

    struct
    {
        const char *name;
        uint8_t reg;
    } regs[] = {
        {"REG_VERSION", REG_VERSION},
        {"REG_OP_MODE", REG_OP_MODE},
        {"REG_FR_MSB", REG_FR_MSB},
        {"REG_FR_MID", REG_FR_MID},
        {"REG_FR_LSB", REG_FR_LSB},
        {"REG_DIO_MAPPING_1", REG_DIO_MAPPING_1},
        {"REG_IRQ_FLAGS", REG_IRQ_FLAGS},
        {"REG_MODEM_CONFIG_1", REG_MODEM_CONFIG_1},
        {"REG_MODEM_CONFIG_2", REG_MODEM_CONFIG_2},
        {"REG_MODEM_CONFIG_3", REG_MODEM_CONFIG_3},
        {"REG_SYNC_WORD", REG_SYNC_WORD},
        {"REG_PA_CONFIG", REG_PA_CONFIG},
        {"REG_OCP", REG_OCP},
        {"REG_LNA", REG_LNA},
        {"REG_FIFO_TX_BASE_ADDR", REG_FIFO_TX_BASE_ADDR},
        {"REG_FIFO_RX_BASE_ADDR", REG_FIFO_RX_BASE_ADDR},
        {"REG_FIFO_ADDR_PTR", REG_FIFO_ADDR_PTR},
        {"REG_PAYLOAD_LENGTH", REG_PAYLOAD_LENGTH},
        {"REG_RX_NB_BYTES", REG_RX_NB_BYTES},
        {"REG_FIFO_RX_CURRENT_ADDR", REG_FIFO_RX_CURRENT_ADDR},
        {"REG_PKT_SNR_VALUE", REG_PKT_SNR_VALUE},
        {"REG_PKT_RSSI_VALUE", REG_PKT_RSSI_VALUE},
        {"REG_RSSI_VALUE", REG_RSSI_VALUE},
    };

    for (size_t i = 0; i < sizeof(regs) / sizeof(regs[0]); ++i)
    {
        if (sx127x_reg_read(dev, regs[i].reg, &v) != SX127X_OK)
        {
            LOG_ERR("source=%s;reason=%s;reg=0x%02X", "sx127x", "spi_read_fail", regs[i].reg);
            ret = SX127X_ERR_SPI;
            continue;
        }

        LOG_CFG("sx127x;addr=0x00;%s=0x%02X", regs[i].name, v);
    }

    return ret;
}
