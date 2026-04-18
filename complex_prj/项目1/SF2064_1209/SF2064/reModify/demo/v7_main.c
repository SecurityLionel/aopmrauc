#include "v7_common.h"
#include "uart.h"
#include "timeService.h"

/****************************************** ������ *******************************************/
#if 1
void main(int argc, char **argv)
{
    int i = 0;
    int irq = atoi(argv[1]);
    int dstId = atoi(argv[2]);

    pthread_t tid;
    int flag  = 0;
    int year = 0, mouth = 0, day = 0, hour = 0, min = 0, second = 0;

    //1 initial v7
    initV7();

    for(; i < 8; i++){
        printf("%x ", v7_pcieRdReg(i * 4));
    }

    printf("\n");

    BTIME time;

    // 2 lun xun fang shi huo qu shou shi xin xi
    getDateFromRtm(&time);

    printf("time:%04d-%02d-%02d %02d:%02d:%02d\n", 2000+time.year, time.mon, time.day, time.hour, time.min, time.sec);

    getV7Version();

    setV7Msi(1, 0, 1);

    int cnt = 0;
    while(1){
        waitV7MsiIntr();
        printf("msi intr\n");
    }
}
#else
void main(int argc, char **argv)
{
    int i = 0;

    //1 initial v7
    initV7();
    getMsiConf();
    manulMsi();

//    printf("DBG:    %x\n", getMsiRegVal(0x4));
//    v7_pcieWrReg(V7_MSI_MODULE + MSI_EN, en);
}
#endif

