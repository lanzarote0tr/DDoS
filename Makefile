all:
	gcc -O2 -Wall ping.c -o ping -lpthread
	sudo ./ping 172.22.240.1:5005
