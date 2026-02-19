#include "ti_msp_dl_config.h"

//Interrrupt enablers
volatile bool ones;
volatile bool tens;
volatile bool hundreds;
volatile bool counter;
volatile bool light_up;
volatile bool change_number;

//Integers in code
int seconds = 0;
int minutes_ones = 0;
int minutes_tens = 0;
int hours = 0;
int hours_ones = 0;
int hours_tens = 0;
int display_counter = 0;
int five_sec_timer = 0;

//Numbers for 7 segments
const uint8_t numbers[10][7] = {
    {1, 1, 1, 1, 1, 1, 0}, //0
    {0, 1, 1, 0, 0, 0, 0}, //1
    {1, 1, 0, 1, 1, 0, 1}, //2
    {1, 1, 1, 1, 0, 0, 1}, //3
    {0, 1, 1, 0, 0, 1, 1}, //4
    {1, 0, 1, 1, 0, 1, 1}, //5
    {1, 0, 1, 1, 1, 1, 1}, //6
    {1, 1, 1, 0, 0, 0, 0}, //7
    {1, 1, 1, 1, 1, 1, 1}, //8
    {1, 1, 1, 1, 0, 1, 1} //9
};

//Segment pins
const uint32_t pins_numbers[7] = {GPIO_GRP_0_PIN_1_PIN, GPIO_GRP_0_PIN_2_PIN, GPIO_GRP_0_PIN_3_PIN, GPIO_GRP_0_PIN_4_PIN, GPIO_GRP_0_PIN_5_PIN, GPIO_GRP_0_PIN_6_PIN, GPIO_GRP_0_PIN_7_PIN}; 
//Digits pins
const uint32_t pins_digits[4] = {GPIO_GRP_1_PIN_9_PIN, GPIO_GRP_1_PIN_10_PIN, GPIO_GRP_1_PIN_11_PIN, GPIO_GRP_1_PIN_12_PIN};

//Digits and segments lighting functions
void display(int position, int number) // Pin groups need sorting
{
    //Clear digits pins
    DL_GPIO_setPins(GPIO_GRP_1_PORT, //digits
        GPIO_GRP_1_PIN_9_PIN |
		GPIO_GRP_1_PIN_10_PIN |
		GPIO_GRP_1_PIN_11_PIN |
		GPIO_GRP_1_PIN_12_PIN);

    //Clear segment pins
    DL_GPIO_clearPins(GPIO_GRP_0_PORT, // segments
        GPIO_GRP_0_PIN_1_PIN |
		GPIO_GRP_0_PIN_2_PIN |
		GPIO_GRP_0_PIN_3_PIN |
		GPIO_GRP_0_PIN_4_PIN |
		GPIO_GRP_0_PIN_5_PIN |
		GPIO_GRP_0_PIN_6_PIN |
		GPIO_GRP_0_PIN_7_PIN |
        GPIO_GRP_0_PIN_0_PIN);

    //Set digit pin
    DL_GPIO_clearPins(GPIO_GRP_1_PORT, pins_digits[position]); // set which digit

    //Set decimal point pin for digit 2
    if (position == 1){
        DL_GPIO_setPins(GPIO_GRP_0_PORT, GPIO_GRP_0_PIN_0_PIN);
    }

    //Loop to light up required segments for number
    int i = 0;
    for (i=0; i<7; i++) {
        if (numbers[number][i] == 1){
            DL_GPIO_setPins(GPIO_GRP_0_PORT, pins_numbers[i]);
        }
    }
}

//Main function
int main(void)
{
    //Initialize the system
    SYSCFG_DL_init();

    //Clear digit pins
    DL_GPIO_setPins(GPIO_GRP_1_PORT, //digits
        GPIO_GRP_1_PIN_9_PIN |
		GPIO_GRP_1_PIN_10_PIN |
		GPIO_GRP_1_PIN_11_PIN |
		GPIO_GRP_1_PIN_12_PIN);

    //Clear segment pins
    DL_GPIO_clearPins(GPIO_GRP_0_PORT, // segments
        GPIO_GRP_0_PIN_1_PIN |
		GPIO_GRP_0_PIN_2_PIN |
		GPIO_GRP_0_PIN_3_PIN |
		GPIO_GRP_0_PIN_4_PIN |
		GPIO_GRP_0_PIN_5_PIN |
		GPIO_GRP_0_PIN_6_PIN |
		GPIO_GRP_0_PIN_7_PIN |
        GPIO_GRP_0_PIN_0_PIN);

    //Enable all required interrupts
    NVIC_EnableIRQ(GPIO_MULTIPLE_GPIOA_INT_IRQN);
    NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_1_INST_INT_IRQN);

    //Set all booleans false
    ones = false;
    tens = false;
    hundreds = false;
    counter = false;
    light_up = false;
    change_number = false;

    //Set all integers to zero
    seconds = 0;
    minutes_ones = 0;
    minutes_tens = 0;
    hours = 0;
    hours_ones = 0;
    hours_tens = 0;
    display_counter = 0;
    five_sec_timer = 0;

    //Start the seconds counter
    DL_Timer_startCounter(TIMER_0_INST);

    //Remains in this loop for the entirety of program
    while (1) {

        //Second detector
        if (counter) {
            counter = false;
            seconds += 1;
        }

        //If seconds reach 60, update all time values
        if (seconds == 60) {
            counter = false;
            seconds = 0;
            minutes_ones += 1;
            if (minutes_ones > 9) {
                minutes_ones = 0;
                minutes_tens += 1;
                if (minutes_tens > 5) {
                    minutes_tens = 0;
                    hours += 1;
                    if (hours > 23) {
                        hours = 0;
                    }
                    hours_ones = hours % 10;
                    hours_tens = hours / 10;
                }
            }
        }

        //If buttons pressed, increase minutes
        if (ones) {
            ones = false;
            minutes_ones += 1;
            if (minutes_ones > 9) {
                minutes_ones = 0;
            }
        }

        //If buttons pressed, increase ten minutes
        if (tens) {
            tens = false;
            minutes_tens += 1;
            if (minutes_tens > 5) {
                minutes_tens = 0;
            }
        }

        //If buttons pressed, increase hour
        if (hundreds) {
            hundreds = false;
            hours += 1;
            if (hours > 23) {
                hours = 0;
            }
            hours_ones = hours % 10;
            hours_tens = hours / 10;
        } 

        //If any button pressed, start timer for 5 se4conds of digits lighting up
        if (light_up == true) {
            DL_Timer_startCounter(TIMER_1_INST);
            five_sec_timer = 0;
            light_up = false;
        }

        //Once any button pressed, turn display on
        if (change_number){
            change_number = false;
            five_sec_timer += 1;

            //Display digit 4
            if (display_counter == 0){
                display_counter += 1;
                display(3, minutes_ones);
            }

            //Display digit 3
            else if (display_counter == 1){
                display_counter += 1;
                display(2, minutes_tens);
            } 

            //Display digit 2
            else if (display_counter == 2){
                display_counter += 1;
                display(1, hours_ones);
            }

            //Display digit 1
            else if (display_counter == 3){
                display_counter = 0;
                display(0, hours_tens);
            }
        }

        //Once 5 seconds of light up is commplete, turn off all GPIO pins and turn off timer.
        if (five_sec_timer == 2500){
            DL_Timer_stopCounter(TIMER_1_INST);
            five_sec_timer = 0;
            DL_GPIO_setPins(GPIO_GRP_1_PORT, //digits
                GPIO_GRP_1_PIN_9_PIN |
		        GPIO_GRP_1_PIN_10_PIN |
		        GPIO_GRP_1_PIN_11_PIN |
		        GPIO_GRP_1_PIN_12_PIN);

            DL_GPIO_clearPins(GPIO_GRP_0_PORT, // segments
                GPIO_GRP_0_PIN_1_PIN |
		        GPIO_GRP_0_PIN_2_PIN |
		        GPIO_GRP_0_PIN_3_PIN |
		        GPIO_GRP_0_PIN_4_PIN |
		        GPIO_GRP_0_PIN_5_PIN |
		        GPIO_GRP_0_PIN_6_PIN |
		        GPIO_GRP_0_PIN_7_PIN |
                GPIO_GRP_0_PIN_0_PIN);
        }

        //remain in low power mode until interrupt occurs
        __WFI();

    }
}

//GPIO interrupt handler
void GROUP1_IRQHandler(void)
{
    switch (DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1)) {
        case GPIO_MULTIPLE_GPIOA_INT_IIDX:
            if (DL_GPIO_readPins(GPIO_GRP_2_PORT, GPIO_GRP_2_PIN_13_PIN)) {
                ones = true; //Button 1
            }
            else if (DL_GPIO_readPins(GPIO_GRP_3_PORT, GPIO_GRP_3_PIN_14_PIN)) {
                tens = true; //Button 2
            }
            else if (DL_GPIO_readPins(GPIO_GRP_4_PORT, GPIO_GRP_4_PIN_15_PIN)) {
                hundreds = true; //Button 3
            }
            light_up = true; //Any GPIO lights up display
            break;
    }
}

//Second interrupt handler (1s)
void TIMER_0_INST_IRQHandler(void)
{
    counter = true;
}

//Display interrupt handler (2ms)
void TIMER_1_INST_IRQHandler(void)
{
    change_number = true;
}