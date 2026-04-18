#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#define RESERVE_START_ADDR    0x50000000000
#define RESERVE_SIZE          (1 * 1024 * 1024)
#define DEV_NAME              "/dev/mem"

void main(void)
{
    int i = 0;
    int fd = -1;
    unsigned char *mAddr;

    fd = open(DEV_NAME, O_RDWR|O_SYNC);
    if(fd == 0){
        printf("[ERR %s %d]    open %s failed\n", __FUNCTION__, __LINE__, DEV_NAME);
        return ;
    }

    mAddr = mmap(NULL, RESERVE_SIZE, PROT_READ|PROT_WRITE, MAP_SHARED, fd, RESERVE_START_ADDR);
    if(mAddr == MAP_FAILED){
        printf("[ERR %s %d]    mmap failed\n", __FUNCTION__, __LINE__);
        close(fd);
        return ;
    }

    munmap(mAddr, RESERVE_SIZE);
    close(fd);
}
