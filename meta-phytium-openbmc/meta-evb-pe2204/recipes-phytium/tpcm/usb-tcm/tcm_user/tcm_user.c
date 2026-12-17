/*
 * Copyright (c) 2025, Phytium Technology Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "tcm_user.h"

#include <string.h>
#include <sys/poll.h>
#include <unistd.h>

#define MAX_BUF_SIZE 4096

int main() {
    int fd_usb, fd_tcm;
    struct pollfd fds[2];
    char* buf = (char*)malloc(MAX_BUF_SIZE);
    if (buf == NULL){
        printf("malloc buf failed");
        exit(EXIT_FAILURE);
    }

    printf("open tcm dev\n");
    fd_tcm = open(TCM_DEVNAME, O_RDWR);
    if (fd_tcm == -1)
    {
        printf("Failed to open DEV_TCM\n");
        exit(EXIT_FAILURE);
    }
    printf("open usb dev\n");
    fd_usb = open(USB_DEVNAME, O_RDWR);
    if (fd_usb == -1)
    {
        printf("Failed to open DEV_USB\n");
        exit(EXIT_FAILURE);
    }
    memset(fds, 0, sizeof(fds));
    fds[0].fd = fd_usb;
    fds[0].events = POLLIN;

    fds[1].fd = fd_tcm;
    fds[1].events = POLLIN;
    int flag = 0;
    while (1)
    {
        if (poll(fds, 2, 5) == -1)
        {
            printf("poll failed\n");
            exit(EXIT_FAILURE);
        }
        if (fds[0].revents == POLLIN && flag == 0)
        {
            DEBUG("");
            uint32_t offset = 0;
            read(fd_usb, buf, USB_READ_WRITE_MAX_SIZE);
            offset += USB_READ_WRITE_MAX_SIZE;
            uint32_t msg_length = ((uint32_t)buf[2] << 24) |
                                  ((uint32_t)buf[3] << 16) |
                                  ((uint32_t)buf[4] << 8) | (uint32_t)buf[5];
            DEBUG("msg_length is %u \n", msg_length);
            DEBUG("Send command: %x %x %x %x %x %x %x %x %x %x \n", buf[0],
                  buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7],
                  buf[8], buf[9]);

            while (msg_length > offset)
            {
                if (msg_length - offset > USB_READ_WRITE_MAX_SIZE)
                {
                    read(fd_usb, buf + offset, USB_READ_WRITE_MAX_SIZE);
                    offset += USB_READ_WRITE_MAX_SIZE;
                }
                else{
                    read(fd_usb, buf + offset, msg_length - offset);
                    offset = msg_length;
                    DEBUG("Get from usb final, command len is %u", msg_length);
                }
            }
            DEBUG("write to /dev/tpm0\n");
            write(fd_tcm, buf, msg_length);
            flag = 1;
        }

        if (fds[1].revents == POLLIN && flag == 1)
        {
            DEBUG("read response from /dev/tcm...\n");
            read(fd_tcm, buf, 4096);
            uint32_t reply_length = ((uint32_t)buf[2] << 24) |
                                    ((uint32_t)buf[3] << 16) |
                                    ((uint32_t)buf[4] << 8) | (uint32_t)buf[5];
            DEBUG("reponse len is %u\n", reply_length);
            DEBUG("reponse is: %x %x %x %x %x %x %x %x %x %x \n", buf[0],
                buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7],
                buf[8], buf[9]);

            uint32_t offset = 0;
            write(fd_usb, buf, USB_READ_WRITE_MAX_SIZE);
            offset += USB_READ_WRITE_MAX_SIZE;
            while (reply_length > offset)
            {
                if (reply_length - offset > USB_READ_WRITE_MAX_SIZE)
                {
                    write(fd_usb, buf + offset, USB_READ_WRITE_MAX_SIZE);
                    offset += USB_READ_WRITE_MAX_SIZE;
                }
                else
                {
                    write(fd_usb, buf + offset, reply_length - offset);
                    offset = reply_length;
                }
            }
            DEBUG("Write usb final, response len is %u\n", reply_length);
            flag = 0;
        }
    }

    free(buf);
    close(fd_usb);
    close(fd_tcm);

    return 0;
}
