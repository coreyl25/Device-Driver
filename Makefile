obj-m += iot_sensor.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

install:
	sudo insmod iot_sensor.ko

uninstall:
	sudo rmmod iot_sensor

reload:
	-sudo rmmod iot_sensor
	make clean
	make
	sudo insmod iot_sensor.ko
	sudo chmod 666 /dev/iot_sensor

test:
	cat /dev/iot_sensor