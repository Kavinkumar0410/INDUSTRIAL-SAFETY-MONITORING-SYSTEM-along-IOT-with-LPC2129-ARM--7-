#include<lpc21xx.h>
#include<string.h>
#include<stdio.h>
#include<stdint.h>
#include "4_bit.h"
void triger()
{
	IOCLR0=1<<5;
	delay_us(2);
	IOSET0=1<<5;
	delay_us(20);
	IOCLR0=1<<5;
}
float adc_value;
	int a;
void ADC_init()
{
PINSEL1|=0x05000000;
ADCR=0x00200604;
}
int ADC_start()
{

	ADCR|=1<<24;
	while(((ADDR>>31)& 1)==0);

	 a=((ADDR>>6)&0x3ff);
	 return ((a*3.3)/1023); 
}

void uart_init(void);
void uart_tx(char);
void uart_string(char*);
void dht11_request(void);
void dht11_response(void);
unsigned char dht11_data(void);
void uart_init(void)
{
	PINSEL0|=0x05;
	U0LCR=0X83;
	U0DLL=97;
	U0DLM=0;
	U0LCR=0X03;
	
}
void uart_tx(char data)
{
	U0THR=data;
	while((U0LSR&(1<<5))==0);
}
void uart_string(char*s)
{
	while(*s)
	{
		uart_tx(*s++);
	}
}
void dht11_request(void)
{
	IO0DIR = IO0DIR | 0x00000010;	
	IO0PIN = IO0PIN & 0xFFFFFFEF; 
	delay(20);
	IO0PIN = IO0PIN | 0x00000010;
}
void dht11_response(void)
{
	IO0DIR = IO0DIR & 0xFFFFFFEF;	
	while( IO0PIN & 0x00000010 );	
	while( (IO0PIN & 0x00000010) == 0 );	
	while( IO0PIN & 0x00000010 );
}
unsigned char dht11_data(void)
{
	int8_t count;
	uint8_t data = 0;
	for(count = 0; count<8 ; count++)	
	{
		while( (IO0PIN & 0x00000010) == 0 );	
		delay_us(30);	
		if ( IO0PIN & 0x00000010 ) 
			data = ( (data<<1) | 0x01 );
		else	
			data = (data<<1);
		while( IO0PIN & 0x00000010 );	
	}
	return data;
}
void esp_init(void)
{
	uart_string("AT\r\n");
	delay(4000);
	uart_string("ATE0\r\n");
	delay(4000);
	uart_string("AT+CWQAP\r\n");
	delay(4000);
	uart_string("AT+CWJAP=\"kavin\",\"kavin0304\"\r\n");
	delay(4000);
	
}


void esp_send(char *val)

{


	uart_string("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80\r\n");

					delay(5000);
		uart_string("AT+CIPSEND=51\r\n");

		delay(5000);

		//need to change the thingspeak write API key accordind to your channel

		uart_string("GET /update?api_key=BY09CJIZN7MHKFFZ&field1=");

		uart_string(val);

		uart_string("\r\n\r\n");

		delay(5000);

		return;
}


int main()
{
	uint8_t humidity_integer, humidity_decimal, temp_integer, temp_decimal, checksum; 
	char data[7];	
	int i;
	char ar[10],arrr[100];
	ADC_init();
	uart_init();
	lcd_init();
	IODIR0 |=1<<5;
	esp_init();
	while(1)
	{
		adc_value=ADC_start();
	cmd(0x80);
	lcd_string("ADC:");
	floate(adc_value);
	sprintf(arrr,"%f",adc_value);
	esp_send(arrr);

	delay(5000);
		dht11_request();
		dht11_response();
		humidity_integer = dht11_data();
		humidity_decimal = dht11_data();
		temp_integer = dht11_data();
		temp_decimal = dht11_data();
		checksum = dht11_data();
		if( (humidity_integer + humidity_decimal + temp_integer + temp_decimal) != checksum )
		{
			cmd(0xc0);
			lcd_string("no data");
		}
		else
		{			
			cmd(0xc0);
			lcd_string("Hum: ");
			memset(data, 0, 7);
			sprintf(data, "%d.%d", humidity_integer,humidity_decimal);
			lcd_string(data);
			esp_send(data);
			cmd(0xc7);
			lcd_string("Temp: ");
			memset(data, 0, 7);
			sprintf(data, "%d.%d", temp_integer,temp_decimal);
			lcd_string(data);
			esp_send(data);
			}	

		triger();
	while((IOPIN0 &(1<<6))==0);
	T0TC=0;
	T0TCR=0X01;
	while(IOPIN0 &(1<<6));
	i=T0TC;
	i=i/54;
	sprintf(ar,"%d",i);
	cmd(0x88);
	lcd_string("d:");
	lcd_string(ar);
	lcd_string("cm");
	delay(1000);
		
		esp_send(ar);
		delay(5000);
		cmd(0x01);

	}
	
}
