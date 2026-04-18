#include "v7_common.h"
#include "uart.h"
#include "timeService.h"

/****************************************** 测试程序 *******************************************/
void main(int argc, char **argv)
{
    int irq = -1;
    int mode = atoi(argv[1]);

    //1 initial v7
    initV7();

    if(mode == 0){
        // 2. 获取中断向量号
        irq = getMsiIrqNum();
        if(irq < 0){
            printf("ERR:    wrong irq:%d\n", irq);
            return ;
        }

        // 3. 配置v7的msi中断模式
        setV7Msi(1, irq, 0);
    }else{
        v7_pcieWrReg(V7_MSI_MODULE + MSI_EN, 1);
        printf("DBG:    en irq!!!\n");
    }
}


