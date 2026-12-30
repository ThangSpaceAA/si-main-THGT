#include "device_memory_api.h"
#include "debug.h"

device_memory::device_memory (PinName di_pin, PinName do_pin, PinName clk_pin, PinName cs_pin, PinName samp)
:SpiFlash25(di_pin,do_pin,clk_pin,cs_pin),SampleAdc(samp)
{
    device_fist_run = false;
}

bool device_memory::mem_init(void)
{
    device_fist_run = false;
    mem_size = SpiFlash25::read_memsize() / (1024 * 1024);
    mem_JEDEC_ID = SpiFlash25::read_id();
    // A blank response can also mean a disconnected SPI device.
    // Only accept an existing, stable identity in the field build.
    if (mem_get_details() == 0) return true;
#ifdef MTFC_FACTORY_PROVISION_BLANK
    // Explicit manufacturing build only. Never provision a partially used unit.
    if (!mem_size || !mem_JEDEC_ID[0] || uint8_t(mem_JEDEC_ID[0]) == 0xff) return false;
    char block[512];
    for (int addr = BLOCK_0; addr <= BLOCK_3; addr += 0x10000) {
        if (!readStable(addr, block, sizeof(block))) return false;
        for (char v : block) if (uint8_t(v) != 0xff) return false;
    }
    device_details = mem_load_default_device_details();
    device_fist_run = mem_get_details() == 0;
    return device_fist_run;
#else
    return false;
#endif
}

type_device_factory_details_t device_memory::mem_get_device_details_t(void)
{
    return device_details;
}

void device_memory::mem_set_device_details_t(type_device_factory_details_t dat)
{
    device_details = dat;
}

int8_t device_memory::mem_get_details(void)
{
    type_device_factory_details_t candidate = {};
    if (!readStable(BLOCK_0, (char *)&candidate, sizeof(candidate)) ||
        memcmp(candidate.license, "SIGNAL TECH CO.,LTD", sizeof("SIGNAL TECH CO.,LTD")) ||
        !candidate.imei[0] || uint8_t(candidate.imei[0]) == 0xff ||
        !memchr(candidate.imei, 0, sizeof(candidate.imei)) ||
        !memchr(candidate.firmwar_version, 0, sizeof(candidate.firmwar_version))) return -1;
    device_details = candidate;
    return 0;
}

type_device_factory_details_t device_memory::mem_load_default_device_details(void)
{
    type_device_factory_details_t temp = {};
    sprintf(temp.firmwar_version,"[%s %s]",__DATE__,__TIME__);
    srand (time(NULL));
    uint32_t rannum = rand();
    if(rannum == 0)
    {
        wait(0.1);
        srand (time(NULL));
        uint32_t rannum = rand();
    }
    sprintf(temp.imei,"Si-mftc-%08X",rannum);
    sprintf(temp.license,"%s","SIGNAL TECH CO.,LTD");
    temp.core_clock_speed = SystemCoreClock;
    temp.memory_size = mem_size;
    mem_save_data(BLOCK_0,(char *)&temp,sizeof(type_device_factory_details_t));
    memset((uint8_t*)&temp,0,sizeof(type_device_factory_details_t));
    wait(0.5);
    mem_read_data(BLOCK_0,(char *)&temp,sizeof(type_device_factory_details_t));
    return temp;
}

void device_memory::mem_re_initialize_imei(void)
{
    type_device_factory_details_t temp;
    temp = mem_get_device_details_t();
    srand (time(NULL));
    uint32_t rannum = rand();
    if(rannum == 0)
    {
        srand (time(NULL));
       // srand(SampleAdc.read_u16());
        wait(0.1);
        uint32_t rannum = rand();
    }
    sprintf(temp.imei,"Si-mftc-%08X",rannum);
    if (mem_save_data(BLOCK_0,(char *)&temp,sizeof(temp))) mem_set_device_details_t(temp);
}

void device_memory::mem_re_initialize_firmware(void)
{
    type_device_factory_details_t temp;
    temp = mem_get_device_details_t();
    sprintf(temp.firmwar_version, "[%s %s]", __DATE__, __TIME__);
    if (mem_save_data(BLOCK_0,(char *)&temp,sizeof(temp))) mem_set_device_details_t(temp);
}

bool device_memory::mem_read_data(int add, char *data, int siz)
{
    return SpiFlash25::read(add, siz, data);
}

bool device_memory::readStable(int add, char *data, int siz)
{
    char check[512];
    if (siz <= 0 || siz > int(sizeof(check))) return false;
    for (int retry = 0; retry < 3; ++retry) {
        if (mem_read_data(add, data, siz) && mem_read_data(add, check, siz) &&
            !memcmp(data, check, siz)) return true;
    }
    return false;
}

bool device_memory::mem_save_data(int add, const char *dat, int siz)
{
    char check[512];
    if (siz > 0 && siz <= int(sizeof(check)) && readStable(add, check, siz)) {
        if (!memcmp(dat, check, siz)) return true;
        if (SpiFlash25::clear_sector(add) && SpiFlash25::write(add, siz, dat) &&
            readStable(add, check, siz) && !memcmp(dat, check, siz)) return true;
    }
    ++failedWrites;
    return false;
}

bool  device_memory::mem_is_device_fist_run(void)
{
    return device_fist_run;
}