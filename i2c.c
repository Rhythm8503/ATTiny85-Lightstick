/******************************************************************
                     || i2c Core Definitions ||
******************************************************************/

#define WAIT_LONG 5
#define WAIT_SHORT 4
#define USISR_CLOCK_8_BITS		0b11110000
#define USISR_CLOCK_1_BIT  		0b11111110

/******************************************************************
                     || i2c Core Functions ||
******************************************************************/

void i2c_start() {
  /* Generate Start Condition inside i2C */
	PORTB |= (1 << PB0); /* SDA Pin is released */
	PORTB |= (1 << PB2); /* SCL Pin is released */
	while (!(PORTB & (1 << PB2)));

	PORTB &= ~(1 << PB0); /* SDA Start condition */

	_delay_us(WAIT_LONG);

	PORTB &= ~(1 << PB2); /* SCl is set LOW */
	PORTB |= (1 << PB0); /* SDA is set HIGH */
}

void i2c_stop() {
  /* Generate Stop Condition inside i2C */
  PORTB &= ~(1 << PB0); /* SDA set LOW */

	PORTB |= (1 << PB2); /* Release SCL Pin */
	while (! (PINB & (1 << PB2)));

	_delay_us(WAIT_LONG);
	PORTB |= (1 << PB0); /* SDA is released */
	_delay_us(WAIT_SHORT);

}

void i2c_scl_toggle(void) {
  USICR |= (1<<USICLK);   // strobe → SCL toggles
  USICR |= (1<<USICLK);   // back to low
}

unsigned char i2c_write(uint8_t addr, uint8_t reg, uint8_t val) {
  i2c_start();
  uint8_t err = i2c_write_byte(addr << 1);
  err |= i2c_write_byte(reg);
  err |= i2c_write_byte(val);
  i2c_stop();
  return err; /* Nothing means successful transfer */
}

unsigned char i2c_read(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t len) {
  i2c_start();
    uint8_t err = i2c_write_byte(addr << 1);          // W
    err |= i2c_write_byte(reg);
    i2c_start();                                          // repeated start
    err |= i2c_write_byte((addr << 1) | 1);           // R

    for (uint8_t i = 0; i < len; ++i) {
        uint8_t ack = (i < len-1) ? 1 : 0;   // ACK except last byte
        buf[i] = i2c_read_byte(ack);
    }
    i2c_stop();
    return err;
}

unsigned char i2c_transfer(unsigned char usisr_mask) {

	PORTB &= ~(1<<PB2);
	USISR = usisr_mask;

	// transfer until counter overflow
	do {
		_delay_us(WAIT_LONG);
		USICR |= (1 << USITC);
		while (! (PINB & (1<<PB2))); //Waiting for SCL to go high
		_delay_us(WAIT_SHORT);
		USICR |= (1 << USITC);
	} while (!(USISR & (1 << USIOIF)));
	_delay_us(WAIT_LONG);

	unsigned char temp = USIDR;
	USIDR = 0xFF; // 0x80 will work too (bit 7)

	return temp; // previous USIDR copy
}

unsigned char i2c_write_byte(unsigned char data) {
	USIDR = data;
	i2c_transfer(USISR_CLOCK_8_BITS);

	// wait for ack
	DDRB &= ~(1<< PB0); // to input
	unsigned char nack = i2c_transfer(USISR_CLOCK_1_BIT);
	DDRB |= (1 << PB0);

	return nack;
}

unsigned char i2c_read_byte(unsigned char nack) {

	DDRB &= ~(1<< PB0); // reciving, so change to input
	unsigned char data = i2c_transfer(USISR_CLOCK_8_BITS);
	DDRB |= (1 << PB0);

	// send nack
	USIDR = nack;
	i2c_transfer(USISR_CLOCK_1_BIT);

	return data;
}


