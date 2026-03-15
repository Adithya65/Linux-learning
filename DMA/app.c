#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define DEVICE "/dev/dma_copy"
#define BUF_SIZE 64

int main()
{
    int fd;
    char write_buf[BUF_SIZE];
    char read_buf[BUF_SIZE];

    memset(write_buf, 0x7, BUF_SIZE);

    fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    printf("Writing to device...\n");

    if (write(fd, write_buf, BUF_SIZE) < 0) {
        perror("write");
        return -1;
    }

    printf("Reading from device...\n");

    if (read(fd, read_buf, BUF_SIZE) < 0) {
        perror("read");
        return -1;
    }

    printf("Data received:\n");

    for (int i = 0; i < BUF_SIZE; i++)
        printf("%02x ", read_buf[i]);

    printf("\n");

    close(fd);
    return 0;
}
