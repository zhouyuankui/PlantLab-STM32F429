"""Prepare a local Keil build from the user's own Apollo course packages."""
from pathlib import Path, PurePosixPath
from zipfile import ZipFile
from xml.etree import ElementTree as ET
import argparse
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCES = {
    4: {'OLED显示实验': ('HARDWARE/OLED/',)},
    5: {'实验10 电容触摸按键实验': ('HARDWARE/TPAD/',)},
    6: {'DHT11数字温湿度传感器实验': ('CORE/', 'HALLIB/', 'HARDWARE/', 'SYSTEM/', 'USER/'),
        'IIC实验': ('HARDWARE/24CXX/',)},
    9: {'实验44 照相机实验': ('HARDWARE/DCMI/', 'HARDWARE/OV5640/')},
    10: {'网络通信实验': ('HARDWARE/LAN8720/', 'MALLOC/', 'LWIP/arch/',
                      'LWIP/lwip-1.4.1/', 'LWIP/lwip_app/lwip_comm/')},
}


def collect(folder):
    files = {}
    for number, modules in SOURCES.items():
        path = folder / f'实验{number}.zip'
        with ZipFile(path, metadata_encoding='gbk') as archive:
            for module, dirs in modules.items():
                found = False
                for name in archive.namelist():
                    _, sep, rel = name.partition('/' + module + '/')
                    if not sep or not rel.startswith(dirs) or name.endswith('/'):
                        continue
                    item = PurePosixPath(rel)
                    if '..' in item.parts or ':' in rel or '\\' in rel:
                        raise ValueError(name)
                    if item.suffix.lower() not in {'.c', '.s', '.h'} and item.name not in {'COPYING','README'}:
                        continue
                    if rel.startswith('USER/') and not item.name.startswith(('stm32','system_stm32','main.h')):
                        continue
                    files[rel] = archive.read(name)
                    found = True
                if not found:
                    raise ValueError(f'{path.name}: missing {module}')
            if number == 10:
                config = next(n for n in archive.namelist() if n.endswith('/网络通信实验/USER/stm32f4xx_hal_conf.h'))
                lan_config = archive.read(config)
    return files, lan_config


def adapt(files, lan_config):
    def patch(path, old, new):
        if old not in files[path]:
            raise ValueError(f'Unexpected driver version: {path}')
        files[path] = files[path].replace(old,new)

    patch('CORE/startup_stm32f429xx.s',b'Stack_Size      EQU     0x400;',b'Stack_Size      EQU     0x2000;')
    patch('HARDWARE/OLED/oledfont.h',b'const unsigned char asc2_',b'static const unsigned char asc2_')
    dht = 'HARDWARE/DHT11/dht11'
    # Retain the vendor header and replace the polling code with TIM5 measurements.
    source = files[dht+'.c']
    files[dht+'.c'] = source[:source.index('//复位DHT11'.encode('gbk'))] + (ROOT/'drivers/dht11_timing.inc').read_bytes()
    header = files[dht+'.h']
    files[dht+'.h'] = header[:header.index(b'u8 DHT11_Init')] + b'''void DHT11_Init(void);
u8 DHT11_Read_Data(u8 *temp, u8 *humi);
extern volatile u32 dht_error;
#endif
'''
    touch = 'HARDWARE/TPAD/tpad.c'
    patch(touch,b'u16 temp;',b'u32 temp;')
    patch(touch,b'TPAD_ARR_MAX_VAL-500',b'20000U')
    patch(touch,b'tpad_default_val>TPAD_ARR_MAX_VAL/2',b'tpad_default_val==0 || tpad_default_val>=19000U')
    patch(touch,b'printf("r:%d\\r\\n",rval);',b'')
    conf='USER/stm32f4xx_hal_conf.h'
    for symbol in ('ETH_RXBUFNB','ETH_TXBUFNB','PHY_SR','PHY_SPEED_STATUS','PHY_DUPLEX_STATUS','LAN8720_PHY_ADDRESS'):
        regex=rb'#define\s+' + symbol.encode() + rb'\s+[^\r\n]*'
        before=re.search(regex.replace(b'LAN8720',b'DP83848'),files[conf]).group()
        patch(conf,before,re.search(regex,lan_config).group())
    lan='HARDWARE/LAN8720/lan8720.c'
    patch(lan,b'u8 macaddress[6];',b'static u8 macaddress[6];')
    patch(lan,b'ETH_RXINTERRUPT_MODE',b'ETH_RXPOLLING_MODE')
    patch(lan,b'HAL_NVIC_EnableIRQ(ETH_IRQn);',b'HAL_NVIC_DisableIRQ(ETH_IRQn);')
    patch(lan,b'!(u32)&DMARxDscrTab||!(u32)&DMATxDscrTab||!(u32)&Rx_Buff||!(u32)&Tx_Buff',b'!DMARxDscrTab || !DMATxDscrTab || !Rx_Buff || !Tx_Buff')
    patch('LWIP/arch/sys_arch.c',b'#include "timer.h"',b'#include "sys.h"')
    patch('LWIP/arch/sys_arch.c',b'return lwip_localtime;',b'return HAL_GetTick();')
    comm='LWIP/lwip_app/lwip_comm/lwip_comm.c'
    patch(comm,b'!(u32)&memp_memory||!(u32)&ram_heap',b'!memp_memory||!ram_heap')
    patch(comm,b'if(retry>5)',b'if(retry>0)')
    patch(comm,b'lwipx->remoteip[3]=104;',b'lwipx->remoteip[3]=10;')
    opts='LWIP/lwip_app/lwip_comm/lwipopts.h'
    files[opts]=re.sub(rb'(#define\s+LWIP_DHCP\s+)1',rb'\g<1>0',files[opts])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archives',type=Path,nargs='?',default=Path.home()/'Downloads')
    args=parser.parse_args()
    files, config=collect(args.archives)
    adapt(files,config)
    for rel,data in files.items():
        target=ROOT/rel
        if not target.resolve().is_relative_to(ROOT): raise ValueError(rel)
        if target.exists() and target.read_bytes()!=data:
            raise SystemExit(f'Not replacing a changed file: {target}')
    for rel,data in files.items():
        target=ROOT/rel
        target.parent.mkdir(exist_ok=True,parents=True)
        if not target.exists(): target.write_bytes(data)
    (ROOT/'OBJ').mkdir(exist_ok=True)
    subprocess.run([sys.executable,str(ROOT/'art/generate.py')],check=True)
    subprocess.run([sys.executable,str(ROOT/'web/pack.py')],check=True)
    for elem in ET.parse(ROOT/'USER/PlantLab.uvprojx').findall('.//FilePath'):
        file=ROOT/'USER'/elem.text.replace('\\','/')
        if not file.is_file(): raise FileNotFoundError(file)
    print(f'Prepared {len(files)} local dependencies. Open USER/PlantLab.uvprojx.')

if __name__=='__main__':
    main()
