/*

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "rs232.h"
#include <stdint.h>

void delay(uint32_t us)
{
#ifdef _WIN32
    // Sleep(ms);
    __int64 time1 = 0, time2 = 0, freq = 0;
    QueryPerformanceCounter((LARGE_INTEGER *)&time1);
    QueryPerformanceFrequency((LARGE_INTEGER *)&freq);
    do
    {
        QueryPerformanceCounter((LARGE_INTEGER *)&time2);
    } while ((time2 - time1) < us);
#else
    usleep(us);
#endif
}

#define BUF_SIZE (1024)
#define FIRMWARE_SIZE (47 * BUF_SIZE) // 47kb

uint8_t APP_BIN[FIRMWARE_SIZE]; // actual file data should be stored here
// WARNING !!! NO DATA OTHER THAN FILE SHOULD BE STORE HERE

void waitForFirmwareUpdateCommand(int comport);
void Send_CRC_RS232(int comport, unsigned char *str);
void recieve_CRC_calculated(int comport);
void sendFileSize(int comport, uint16_t fileSize);
void sendActualFileData(int comport, int count, int fileSize);
uint16_t readFileData(char *binaryFile, FILE **fptr);

int main(int argc, char *argv[])
{
    int comport;
    char uart_mode[] = "8N1";  // 8-bits data, No Parity bits, 1-Stop bit
    int baudRate = 115200;     // 9600 bits/sec
    char binaryFile[BUF_SIZE]; // binary file size
    FILE *fptr = NULL;

    int count = 0;

    if (argc != 3)
    {
        printf("Please Give the COM PORT and Application execuatable path\n");
        printf("Example : ./upload_firmware 8 ../Application/Debug/Blink.bin\n");
        exit(1);
    }

    // Get the comport number and binary file name
    comport = atoi(argv[1]) - 1; // for windows COM1 means 0
    memset(binaryFile, 0, BUF_SIZE);
    strcpy(binaryFile, argv[2]);

    // Open COM port
    if (RS232_OpenComport(comport, baudRate, uart_mode, 0) == 1) // returns 1 if COM port not opens
    {
        printf("Failed to Open COM PORT\n");
        exit(1);
    }
    printf("---------------------Opened COM PORT---------------------\n");

    // we will read file data and write it into APP_BIN global buffer and it returns size of file
    uint16_t fileSize = readFileData(binaryFile, &fptr);

    // we will wait till firmware update command comes from the microcontroller at the time of booting (at bootloader stage)
    waitForFirmwareUpdateCommand(comport);

    // now send the file size to the controller
    sendFileSize(comport, (uint16_t)fileSize);

    // Sending CRC
    Send_CRC_RS232(comport, APP_BIN); // first 2 bytes of file are crc bytes so increasing counter (i) to 2
    count = 2;

    // now send the actual firmware data
    sendActualFileData(comport, count, fileSize);

    printf("Firmware Updated\n");
    recieve_CRC_calculated(comport);

    fclose(fptr);
    RS232_CloseComport(comport);

    return 0;
}

uint16_t readFileData(char *binaryFile, FILE **fptr)
{
    // Open binary file provided and copy the file data to APP_BIN Buffer
    *fptr = fopen(binaryFile, "rb");
    if (*fptr == NULL)
    {
        printf("Failed to Open File %s\n", binaryFile);
        exit(1);
    }
    fseek(*fptr, 0, SEEK_END);          // got to END of file
    long fileSize = (long)ftell(*fptr); // returns the number of bytes from starting
    fseek(*fptr, 0, SEEK_SET);          // again go the START of file

    if (fileSize > (long)FIRMWARE_SIZE)
    {
        printf("APPLICATION SIZE MORE THAN FIRMWARE SIZE\n");
        exit(1);
    }

    if ((long)fread(APP_BIN, 1, fileSize, *fptr) != fileSize) // read whole file in APP_BIN global buffer
    {
        printf("BINARY READ FAILED!!!\n");
        exit(1);
    }
    return fileSize;
}

void waitForFirmwareUpdateCommand(int comport)
{
    unsigned char recievedByte = 0;
    // read the firmware update command 'g' if sends from Micocontroller
    printf("!!!!!!!!!!!!!!!!Waiting for FIRMWARE Update START Command!!!!!!!!!!!!!!!!\n");
    do
    {
        delay(100);
        RS232_PollComport(comport, &recievedByte, 1);
    } while (recievedByte != 'f');

    printf("Firmware update requested.....\n");

    // sends the acknoledgement to Microcontroller as 'r'
    delay(100);
    unsigned char tx = 'r';
    if (RS232_SendByte(comport, tx) == 1)
    {
        printf("FIRMWARE UPDATE ACKNOLEDGMENT SENDING FAILED....\n");
        exit(1);
    }
    printf("Firware Update Acknowledgement send\n");
}

void sendFileSize(int comport, uint16_t fileSize)
{
    unsigned char recievedByte = 0;

    // Now sends the file size (on request of 'y' and 'x' sends the complete size to uC)
    printf("---------------------Sending Firmware Size---------------------\n");
    printf("Application File size Sent: %d bytes\n", fileSize);

    do
    {
        delay(100);
        RS232_PollComport(comport, &recievedByte, 1); // expect 0xCA --> size sending command
    } while (recievedByte != 0xCA);
    unsigned char sendfilesize[2];
    sendfilesize[0] = (fileSize & 0xFF);
    sendfilesize[1] = ((fileSize >> 8) & 0xFF);
    RS232_SendBuf(comport, sendfilesize, sizeof(sendfilesize));

    // again recieve file size for confirmation                         (DEBUGGING...........s)
    unsigned char recievedfilesize[2] = {0};
    delay(10000);
    RS232_PollComport(comport, recievedfilesize, 2); // expected 'x'
    uint16_t fileSizerecived = recievedfilesize[0] + (recievedfilesize[1] << 8);
    printf("Application File size Recieved = %d\n", (uint16_t)fileSizerecived);

}

void Send_CRC_RS232(int comport, unsigned char *str)
{
    printf("---------------------Sending CRC---------------------\n");

    unsigned char recievedByte = 0;
    do
    {
        delay(100);
        RS232_PollComport(comport, &recievedByte, 1); // expect 0xC0 --> size sending command
    } while (recievedByte != 0xC0);

    uint8_t crc[2] = {0};
    crc[0] = str[0];
    crc[1] = str[1];

    uint16_t printCrc = crc[0] + (crc[1] << 8);
    printf("Send CRC = %X\n", (uint16_t)printCrc);

    RS232_SendBuf(comport, crc, sizeof(crc));

    // again recieve Sent CRC for confirmation                         (DEBUGGING...........s)
    unsigned char recievedCRC[2] = {0};
    delay(10000);
    RS232_PollComport(comport, recievedCRC, 2);
    uint16_t CRCrecieved = recievedCRC[0] + (recievedCRC[1] << 8);
    printf("recieved CRC = %X\n", (uint16_t)CRCrecieved);
}

void recieve_CRC_calculated(int comport)
{
    printf("---------------------Getting Stored and Calculated CRC from Flash---------------------\n");
    // recieve calculated CRC
    unsigned char recievedByte = 0;
    unsigned char recievedCRCStoredFlash[2] = {0};
    do
    {
        RS232_PollComport(comport, &recievedByte, 1); // expect 0xC0 --> size sending command
    } while (recievedByte != 0xC0);

    delay(1000);
    RS232_PollComport(comport, recievedCRCStoredFlash, 2);

    uint16_t CRCStoredFlash = recievedCRCStoredFlash[0] + (recievedCRCStoredFlash[1] << 8);
    printf("Stored CRC FLASH = %X\n", (uint16_t)CRCStoredFlash);

    // wait for CRC calculated from flash
    recievedByte = 0;
    unsigned char recievedCRCCalculated[2] = {0};
    do
    {
        RS232_PollComport(comport, &recievedByte, 1); // expect 0xC0 --> size sending command
    } while (recievedByte != 0xCC);

    delay(1000);
    RS232_PollComport(comport, recievedCRCCalculated, 2);

    uint16_t CRCrecievedCalculated = recievedCRCCalculated[0] + (recievedCRCCalculated[1] << 8);
    printf("calculated CRC FLASH = %X\n", (uint16_t)CRCrecievedCalculated);

    if(CRCStoredFlash == CRCrecievedCalculated)
    {
        printf("CRC matched jumping to application...........\n");
    }
    else
    {
        printf("CRC doesn't match  => Firmware corrupted\n");
    }
}


void sendActualFileData(int comport, int sentByte, int fileSize)
{
    #define CHUNK_SIZE   8
    unsigned char recievedByte = 0;
    uint16_t count = 0;
    //char buf[8];

    printf("---------------------SENDING DATA---------------------\n");
    while (sentByte < fileSize )
    {
        recievedByte = 0;
        uint16_t bytestoSend = ((fileSize - sentByte) > CHUNK_SIZE) ? CHUNK_SIZE : (fileSize - sentByte);
        
        // wait for acknowledgement from bootloader
        do
        {
            RS232_PollComport(comport, &recievedByte, 1); // expected 0XCC
        } while (recievedByte != 0xCC);

        delay(1000);
        if (RS232_SendBuf(comport, &APP_BIN[sentByte], bytestoSend) == -1)
        {
            printf("OTA DATA SEND ERROR\n");
            break;
        }
        
        sentByte += bytestoSend;

        if (((++count * CHUNK_SIZE) % BUF_SIZE) ==  0)
        {
            printf("Block %d Transmitted\n", ((count * CHUNK_SIZE) / BUF_SIZE));
        }
    }
}