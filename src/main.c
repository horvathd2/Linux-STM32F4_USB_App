#include "config.h"
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <pthread.h>
#include <unistd.h>
#include <linux/joystick.h>

uint8_t calc_checksum(uint8_t* buf, uint16_t len)
{
    uint8_t s = 0;
    for(uint16_t i = 0; i<len; i++) s += buf[i];
    return s;
}

int main(void)
{
    // === Open Serial for STM32 ===
    const char* stm32f4_path = "/dev/serial/by-id/usb-STMicroelectronics_STM32_Virtual_ComPort_376838503433-if00";
    int usb_fd = open(stm32f4_path, O_RDWR | O_NOCTTY);
    struct termios tty;

    tcgetattr(usb_fd, &tty);
    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);
    tcsetattr(usb_fd, TCSANOW, &tty);

    // === Open joystick ===
    int joy_fd = open("/dev/input/by-id/usb-Thrustmaster__Inc._USB_Game_Controllers-joystick", O_RDONLY);
    if (joy_fd < 0) {
        perror("Could not open joystick");
        return 1;
    }

    // === Read joystick events ===
    struct js_event e;

    //Cmd_Type cmd_usb_pack;

    int16_t setp1 = 10, setp2 = 20, setp3 = 30, setp4 = 40;

    USB_Packet usb_pack = {
        .str = 0xAA,
        .cmd = CMD_CONN,
        .sp1 = setp1,
        .sp2 = setp2,
        .sp3 = setp3,
        .sp4 = setp4,
    };

    while(1)
    {
        // usb_pack.cmd = CMD_CONN;
        // usb_pack.chksum = calc_checksum((uint8_t*)&usb_pack, sizeof(usb_pack)-1);
        // write(usb_fd, &usb_pack, sizeof(usb_pack));
        // sleep(1);

        // usb_pack.cmd = CMD_DISC;
        // write(usb_fd, &usb_pack, sizeof(usb_pack));
        // usb_pack.chksum = calc_checksum((uint8_t*)&usb_pack, sizeof(usb_pack)-1);
        // write(usb_fd, &usb_pack, sizeof(usb_pack));
        // sleep(1);

        ssize_t bytes = read(joy_fd, &e, sizeof(e));
        if (bytes != sizeof(e)) continue;

        e.type &= ~JS_EVENT_INIT;

        if (e.type == JS_EVENT_BUTTON) {
            if (e.number == 0) usb_pack.cmd = CMD_CONN;
            if (e.number == 1) usb_pack.cmd = CMD_DISC;
        }

        if (e.number == 0) usb_pack.sp1 = e.value;   // Axis 0 = X
        if (e.number == 1) usb_pack.sp2 = e.value;   // Axis 1 = Y

        usb_pack.chksum = calc_checksum((uint8_t*)&usb_pack, sizeof(usb_pack)-1);
        write(usb_fd, &usb_pack, sizeof(usb_pack));

        printf("\nLOG: str: %d, cmd: %d, sp1: %d, sp2: %d, sp3: %d, sp4: %d", usb_pack.str, usb_pack.cmd, 
                usb_pack.sp1 , usb_pack.sp2 , usb_pack.sp3 , usb_pack.sp4);
    }

    close(usb_fd);
    close(joy_fd);
    return 0;
}