Note : 
1.  This project is same as UART_bootloader only change is that while data transfer we will transfer 8-byte (customizable so that data can be transferred fast) then acknowledgment, not byte by byte like previous project (UART_bootloader)
2.  If you want acknowledgement to be after 8,16,32 byte then change it in bootloader code as well as Firmware flashing utility (upload_firmware_crc_chunk.c)
3.  It is advised to use this because data transfer will be fast
4.  For the first time bootloader code needs to be flashed through ST-Link/Debugger
-------------------------------------------------------------------------------------------------------------------------
                                    STEPS FOR COMPILATION

1.  Compile the firmware utility software (if you want to change anything then compile it else you can use executable directly)

    "gcc upload_firmware_crc_chunk.c RS232/rs232.c -IRS232 -Wall -Wextra -o2 -o upload_firmware_crc_chunk"

2.  Compile Application code using STMCube IDE and generate .bin file 

3. Embed/include CRC into application binary file (Give the application binary file path here)

    "python3 crc_generator.py ~khan/STM32CubeIDE/workspace_1.18.1/application_UART/Debug/application_UART.bin"
    
    output will be (.khan file = CRC (2-bytes) + .bin file)
    ✅ CRC (bootloader style) = 0xC1DA
    📦 Output file saved: /home/khan/STM32CubeIDE/workspace_1.18.1/application_UART/Debug/application_UART_0xC1DA.khan

4. Flash the code in Microcontroller (First restart Microcontroller then run the below command or vice-versa is also possible)

    "./upload_firmware_crc_chunk COM_PORT .khan file path"
    eg.
    "./upload_firmware_crc_chunk 17 ~khan/STM32CubeIDE/workspace_1.18.1/application_UART/Debug/application_UART_0xC1DA.khan" 

-------------------------------------------------------------------------------------------------------------------------


                                PROTOCOL INFORMATION

1.  On RESET : MCU send 'f' for 10 seconds (you can vary according to your need) 
2.  PC Flashing utility "upload_firmware_crc_chunk" if it recived 'f' then it sends acknowledgement -> 'r'
3.  When MCU recived 'r' means there is firmware update request
4.  Then MCU sends 0xCA --> PC sends file size of 2-bytes to MCU
5.  Then MCU sends 0xC0 --> PC sends CRC of 2-bytes to MCU
6.  Then Actual file data is transferred as below : 
    MCU sends 0xCC       --> PC sends 8-byte file data

-------------------------------------------------------------------------------------------------------------------------

                                    INFORMATION/REFERENCES

1.  For Generating .bin file in STM32Cube IDE 
    => properties>C/C++ Build>Settings>MCU/MPU Post build outputs> tick (convert to binary and hex)
2.  For RS232 communication with PC GNU library is used : https://www.teuniz.net/RS-232/
3.  Reference is taken from : https://embetronicx.com/bootloader-tutorials/

-------------------------------------------------------------------------------------------------------------------------

                                    LIST OF COM PORTS

port nr.	Linux	windows
0	        ttyS0	COM1
1	        ttyS1	COM2
2	        ttyS2	COM3
3	        ttyS3	COM4
4	        ttyS4	COM5
5	        ttyS5	COM6
6	        ttyS6	COM7
7	        ttyS7	COM8
8	        ttyS8	COM9
9	        ttyS9	COM10
10	        ttyS10	COM11
11	        ttyS11	COM12
12	        ttyS12	COM13
13	        ttyS13	COM14
14	        ttyS14	COM15
15	        ttyS15	COM16
16	        ttyUSB0	COM17
17	        ttyUSB1	COM18
18	        ttyUSB2	COM19
19	        ttyUSB3	COM20
20	        ttyUSB4	COM21
21	        ttyUSB5	COM22
22	        ttyAMA0	COM23
23	        ttyAMA1	COM24
24	        ttyACM0	COM25
25	        ttyACM1	COM26
26	        rfcomm0	COM27
27	        rfcomm1	COM28
28	        ircomm0	COM29
29	        ircomm1	COM30
30	        cuau0	COM31
31	        cuau1	COM32
32	        cuau2	n.a.
33	        cuau3	n.a.
34	        cuaU0	n.a.
35	        cuaU1	n.a.
36	        cuaU2	n.a.
37	        cuaU3	n.a.

POSSIBLE BAUD RATES
Linux	        windows
50	            n.a.
75	            n.a.
110	            110
134	            n.a.
150	            n.a.
200	            n.a.
300	            300
600	            600
1200	        1200
1800	        n.a.
2400	        2400
4800	        4800
9600	        9600
19200	        19200
38400	        38400
57600	        57600
115200	        115200
230400	        128000
460800	        256000
500000	        500000
576000	        n.a.
921600	        921600
1000000	        1000000
1152000	        n.a.
1500000	        1500000
2000000	        2000000
2500000	        n.a.
3000000	        3000000
3500000	        n.a.
4000000	        n.a.

MODE
8N1
8O1
8E1
8N2
8O2
8E2
7N1
7O1
7E1
7N2
7O2
7E2
6N1
6O1
6E1
6N2
6O2
6E2
5N1
5O1
5E1
5N2
5O2
5E
