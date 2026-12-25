/*
 * serial.cpp


 *
 *  Created on: 16 d�c. 2016
 *      Author: NEi-PC7
 */

#include <stdint.h>
#include <stdio.h>
#include <unistd.h>     //Used for UART
#include <fcntl.h>      //Used for UART
#include <termios.h>    //Used for UART
#include <sys/time.h>
#include "serial.h"
#include "../utils.h"

int uartFd = -1;
#ifdef BUILD_SIMU

#include <memory> // Pour std::unique_ptr
#include "clientTCP.hpp"
std::unique_ptr<TcpClient> g_tcpClient;

void writeToSerial(const unsigned char* i_pData, uint32_t i_size)
{
	g_tcpClient->write(i_pData, i_size);
}

bool readSerial(unsigned char* o_buffer, uint32_t i_maxSize)
{
	g_tcpClient->read(o_buffer, i_maxSize);
	return true;
}

bool openSerial(const char*)
{
  puts("openSerial");
	g_tcpClient.reset(new TcpClient("127.0.0.1", 5000));
	return true;
}

void closeSerial()
{
	g_tcpClient.reset();
}

const int* getSerialFd()
{
	if (g_tcpClient)
	{
		uartFd = g_tcpClient->getSerialFd();
	}
	else
	{
		puts("Pas de client TCP instanci�");
		exit(1);
	}
	return &uartFd;
}

#else


void writeToSerial(const unsigned char* i_pData, uint32_t i_size)
{
  /*
  static struct timeval gSerialTime1;
  static struct timeval gSerialTime2;
  static struct timeval gSerialTime3;

  gettimeofday(&gSerialTime1, NULL);*/

  if(uartFd != -1)
  {
    int count = write(uartFd, i_pData, i_size);    //Filestream, bytes to write, number of bytes to write
    //gettimeofday(&gSerialTime2, NULL);


    //timeval_subtract (&gSerialTime3, &gSerialTime2, &gSerialTime1);
    //uint32_t locdiff = gSerialTime3.tv_sec * 1000000 + gSerialTime3.tv_usec;
    //printf("Serial write duration : %u us\n", locdiff);

    if (count < 0)
    {
      printf("UART TX error\n");
    }
    //temp
    else
    {
      /*printf("==>> TxSerial (%d) : ", count);
      for(uint32_t i = 0 ; i < i_size ; i++)
      {
        printf("%02X ", i_pData[i]);
      }
      printf("\n");*/
    }
  }
  //gettimeofday(&gSerialTime2, NULL);
  //timeval_subtract (&gSerialTime3, &gSerialTime2, &gSerialTime1);
  //uint32_t locdiff = gSerialTime3.tv_sec * 1000000 + gSerialTime3.tv_usec;
  //printf("Serial writeToSerial duration : %u us\n", locdiff);
}


bool readSerial(unsigned char* o_buffer, uint32_t i_maxSize)
{
  bool success = true;
  if (uartFd != -1)
  {
    int bytesWaiting = i_maxSize;
    int bufPos = 0;
    while(bytesWaiting != 0)
    {
      int rx_length = read(uartFd, &(o_buffer[bufPos]), bytesWaiting);    //Filestream, buffer to store in, number of bytes to read (max)
      if (rx_length < 0)
      {
        printf("Erreur lecture UART (%d octets attendus). Code : %d\n", i_maxSize, rx_length);
        bytesWaiting = 0;
        success = false;
      }
      else if (rx_length != 0)
      {
        bytesWaiting -= rx_length;
        bufPos       += rx_length;
      }
    }
  }
  else
  {
    success = false;
  }

  return success;
}

bool openSerial(const char* i_device)
{
  bool success = true;
  uartFd = open(i_device, O_RDWR | O_NOCTTY);    //Open in non blocking read/write mode
  if (uartFd == -1)
  {
    //ERROR - CAN'T OPEN SERIAL PORT
    printf("Error - Unable to open UART %s.  Ensure it is not in use by another application\n", i_device);
    success = false;
  }
  else
  {
    //CONFIGURE THE UART
    //The flags (defined in /usr/include/termios.h - see http://pubs.opengroup.org/onlinepubs/007908799/xsh/termios.h.html):
    //  Baud rate:- B1200, B2400, B4800, B9600, B19200, B38400, B57600, B115200, B230400, B460800, B500000, B576000, B921600, B1000000, B1152000, B1500000, B2000000, B2500000, B3000000, B3500000, B4000000
    //  CSIZE:- CS5, CS6, CS7, CS8
    //  CLOCAL - Ignore modem status lines
    //  CREAD - Enable receiver
    //  IGNPAR = Ignore characters with parity errors
    //  ICRNL - Map CR to NL on input (Use for ASCII comms where you want to auto correct end of line characters - don't use for bianry comms!)
    //  PARENB - Parity enable
    //  PARODD - Odd parity (else even)
    struct termios options;
    tcgetattr(uartFd, &options);
    options.c_cflag = B460800 | CS8 | CLOCAL | CREAD;   //<Set baud rate
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcflush(uartFd, TCIFLUSH);
    tcsetattr(uartFd, TCSANOW, &options);
  }
  return success;
}

void closeSerial()
{
  if(uartFd != -1)
  {
    close(uartFd);
    uartFd = -1;
  }
}

const int* getSerialFd()
{
  return &uartFd;
}

#endif
