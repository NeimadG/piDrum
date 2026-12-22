/*
 * serial.h
 *
 *  Created on: 16 déc. 2016
 *      Author: NEi-PC7
 */

#ifndef SRC_UNO_SERIAL_H_
#define SRC_UNO_SERIAL_H_

#define SERIAL_DEVICE_NAME "/dev/ttyACM0"

void writeToSerial(const unsigned char* i_pData, uint32_t i_size);

bool readSerial(unsigned char* o_buffer, uint32_t i_maxSize);

bool openSerial(const char* i_device);
void closeSerial();
const int* getSerialFd();
#endif /* SRC_UNO_SERIAL_H_ */
