DRIVER := ly_p2s_driver

KERNEL_VERSION := $(shell uname -r)
KERNELDIR = /lib/modules/$(KERNEL_VERSION)/build

ccflags-y := -DLOG_PREFIX=\"$(DRIVER):\ \"
$(DRIVER)-y :=	ly_p2s_k7.o

obj-m += $(DRIVER).o

SRC := $(shell pwd)

modules:
	$(MAKE) -C $(KERNELDIR) M=$(SRC) modules

modules_install:
	$(MAKE) -C $(KERNELDIR) M=$(SRC) modules_install

.PHONY: clean
clean:
	rm -f *.o *~ core .depend .*.cmd *.ko *.mod.c
	rm -f Module.markers Module.symvers modules.order
	rm -rf .tmp_versions Modules.symvers *.mod

