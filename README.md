# Minimal Linux I2C
This is a miniaml example of using I2C at Liunx applications
## Usage

```
gcc xxx.c -o xxx
sudo ./xxx
```
Where xxx can be aht10.c/oled.c/oled_aht.c
## Content
- aht10.c : Drive aht10 sensor (Default at I2C2, Adjustable)
- oled.c : Drive sh1106 oled (Default at I2C7,Adjustable)
- oled_aht.c: Drive both above
## Notes
- The font is automatically gened and can be very ugly
- Before try example, please make sure the device is connected by
```
sudo apt-get install i2c-tools
```
(If not installed i2c-tools yet)

```
sudo i2cdetect -y [N]
```
Where N is the connected I2C Bus, and you should see some number if you have device connected.

- You can also avoid sudo by 
```
sudo usermod -aG i2c $USER
```