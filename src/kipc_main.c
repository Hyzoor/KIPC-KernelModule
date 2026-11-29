#include <linux/module.h>	/* Needed by all the modules */
#include <linux/kernel.h>	/* Needed for KERN_INFO */
#include "../include/kipc_device.h"


#define LICENSE			"GPL"
#define AUTHOR			"Fernando Marcilla <mkiii@hotmail.es>"
#define DESCRIPTION		"Simple IPC module"


static int __init kipc_init(void)
{
	pr_info("KIPC: Cargando modulo\n");
	int ret = kipc_device_init();

	if(ret < 0){
		pr_err("KIPC: Error inicializando dispositivo\n");
		return ret;
	}

	pr_info("KIPC: Modulo cargado existosamente\n");
	return 0;
}

static void __exit kipc_exit(void)
{
	kipc_device_exit();
	pr_info("KIPC: Modulo descargado existosamente\n");
}


module_init(kipc_init);
module_exit(kipc_exit);


MODULE_LICENSE(LICENSE);
MODULE_AUTHOR(AUTHOR);
MODULE_DESCRIPTION(DESCRIPTION);


