#ifndef LUCID_SPI_H_
#define LUCID_SPI_H_

struct lucid_spi_boot_params {
  int fd;
  int speed;  // Use 0 for default.
};

#define LUCID_SPI_TEST_RW    _IO('L', 0)
#define LUCID_SPI_WRITE_FILE _IOW('L', 1, struct lucid_spi_boot_params)
#define LUCID_SPI_READ       _IO('L', 2)

#endif
