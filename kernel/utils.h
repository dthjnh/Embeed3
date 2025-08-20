// utils.h

void drawChar(unsigned char ch, int x, int y, unsigned int attr, int zoom);
void drawString(int x, int y, char *str, unsigned int attr, int zoom);
void wait_msec(unsigned int n);
void set_wait_timer(int set, unsigned int msVal);
void welcome_message();
void drawPicture(const unsigned long *picture, int width, int height, int x, int y);
void drawPicHandler();
void runVideo();
void colored_text(char *color, char *text);
void about();

extern const unsigned long picture_1536x2048px[];
extern const unsigned long* epd_bitmap_allArray[74];