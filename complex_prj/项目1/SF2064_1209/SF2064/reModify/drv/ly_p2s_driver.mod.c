#include <linux/build-salt.h>
#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__attribute__((section(".gnu.linkonce.this_module"))) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used
__attribute__((section("__versions"))) = {
	{ 0xab48eabe, "module_layout" },
	{ 0xbdcd6175, "cdev_del" },
	{ 0x6127acc0, "kmalloc_caches" },
	{ 0xcee8fb8f, "cdev_init" },
	{ 0x1fdc7df2, "_mcount" },
	{ 0x9516f664, "dma_release_from_dev_coherent" },
	{ 0x870bfaf0, "pci_write_config_word" },
	{ 0x86a1664f, "iomem_resource" },
	{ 0xc625781b, "__mutex_do_init" },
	{ 0xa6c80c6f, "pci_disable_device" },
	{ 0x84bc974b, "__arch_copy_from_user" },
	{ 0xdb29b341, "__rt_mutex_init" },
	{ 0x25170ad2, "down_interruptible" },
	{ 0xad27f361, "__warn_printk" },
	{ 0x32d5ec2f, "device_destroy" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0xf01798dd, "dma_alloc_from_dev_coherent" },
	{ 0x2850a096, "__init_waitqueue_head" },
	{ 0xabb9f6ea, "pci_set_master" },
	{ 0xdcb764ad, "memset" },
	{ 0x7c32d0f0, "printk" },
	{ 0xc3fd3834, "pci_read_config_word" },
	{ 0x8873417d, "device_create" },
	{ 0xcd3248c8, "pci_find_capability" },
	{ 0xcd3263, "cdev_add" },
	{ 0xb35dea8f, "__arch_copy_to_user" },
	{ 0x3c1902d9, "__release_region" },
	{ 0x5eb0c913, "pci_unregister_driver" },
	{ 0xe18881fb, "kmem_cache_alloc_trace" },
	{ 0xdaf0c86e, "pci_ioremap_bar" },
	{ 0xd0fd4516, "dummy_dma_ops" },
	{ 0x37a0cba, "kfree" },
	{ 0xf4b0870e, "remap_pfn_range" },
	{ 0xcf2a6966, "up" },
	{ 0xf30b13ec, "__pci_register_driver" },
	{ 0xa78fc73c, "class_destroy" },
	{ 0x45a55ec8, "__iounmap" },
	{ 0x12dd6df2, "pci_get_device" },
	{ 0xe41823de, "pci_enable_device" },
	{ 0x616515cc, "__class_create" },
	{ 0xeac20d8e, "pci_request_region" },
	{ 0x88db9f48, "__check_object_size" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";

MODULE_ALIAS("pci:v000010EEd00007028sv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd0000FFFFsv*sd*bc*sc*i*");
MODULE_ALIAS("pci:v000010EEd0000FFFFsv*sd*bc*sc*i*");

MODULE_INFO(srcversion, "B715DB90B9F78E9D1419489");
