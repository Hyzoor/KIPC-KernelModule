
obj-m += kipc.o
kipc-m := kipc_main.o kipc_device.o kipc_session.o kipc_mailbox.o

KDIR := /lib/modules/$(shell uname -r)/build/
PWD := $(shell pwd)

all:
	make -C  $(KDIR) M=$(PWD) modules
clean:
	make -C $(KDIR) M=$(PWD) clean
