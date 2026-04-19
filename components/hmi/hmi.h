#ifndef HMI_H
#define HMI_H

// Include any necessary libraries or headers

// Declare any constants or global variables
typedef enum {
    HMI_INIT,
    HMI_SAVE,
    HMI_OK,
    HMI_ERROR
} HMIState;


void hmi_setstate(HMIState state);
HMIState hmi_getstate();
void hmi_led_init();
void hmi_queue_state(HMIState state);
void hmi_wait_for_init();

// Declare any classes or structs

// Declare any function prototypes

#endif // HMI_H