/*
 * state.c
 *
 *  Created on: Mar 25, 2026
 *      Author: nicolas
 */
#include <stdio.h>
#include <stdlib.h>
#include "main.h"
#include "state.h"

static State_t currentState;

void FSM_Init(){
	currentState = STATE_INIT;
}

void FSM_Update(h_control_t *hctrl){
	switch (currentState)
	{
	case STATE_INIT:
	{
		currentState = STATE_IDLE;
		hctrl->loop_status = LOOP_UNDEFINED;
		hctrl->pwm_status = PWM_DISABLED;
		break;
	}

	case STATE_IDLE:
	{
		if(hctrl->loop_status == LOOP_OPENED){
			currentState = STATE_LOOP_OPENED;
		} else if(hctrl->loop_status == LOOP_CLOSED){
			currentState = STATE_LOOP_CLOSED;
		} else{
			currentState = STATE_IDLE;
		}
		break;
	}

	case STATE_LOOP_OPENED:
	{
		if(hctrl->loop_status == LOOP_OPENED){
			currentState = STATE_LOOP_OPENED;
		} else if(hctrl->loop_status == LOOP_CLOSED){
			currentState = STATE_LOOP_CLOSED;
		} else{
			currentState = STATE_IDLE;
		}

		if(hctrl->pwm_status == PWM_ENABLED){
			if(hctrl->hmotor->started == 0){
				motorStart(hctrl->hmotor);
			}
		}
		else if(hctrl->pwm_status == PWM_DISABLED){
			motorStop(hctrl->hmotor);
		}
		break;
	}

	case STATE_LOOP_CLOSED:
	{
		if(hctrl->loop_status == LOOP_OPENED){
			currentState = STATE_LOOP_OPENED;
		} else if(hctrl->loop_status == LOOP_CLOSED){
			if(hctrl->pwm_status == PWM_DISABLED){
				currentState = STATE_LOOP_CLOSED_CONFIG;
			}
			else if(hctrl->pwm_status == PWM_ENABLED){
				currentState = STATE_LOOP_CLOSED;
			}
		} else{
			currentState = STATE_IDLE;
		}

		if(hctrl->pwm_status == PWM_ENABLED){
			if(hctrl->hmotor->started == 0){
				motorStart(hctrl->hmotor);
			}
		}
		else if(hctrl->pwm_status == PWM_DISABLED){
			motorStop(hctrl->hmotor);
		}
		break;
	}

	case STATE_LOOP_CLOSED_CONFIG:
	{
		if(hctrl->loop_status == LOOP_OPENED){
			currentState = STATE_LOOP_OPENED;
		} else if(hctrl->loop_status == LOOP_CLOSED){
			if(hctrl->pwm_status == PWM_DISABLED){
				currentState = STATE_LOOP_CLOSED_CONFIG;
			}
			else if(hctrl->pwm_status == PWM_ENABLED){
				currentState = STATE_LOOP_CLOSED;
			}
		} else{
			currentState = STATE_IDLE;
		}
		break;
	}

	case STATE_CURRENT_OVERLOAD:
	{
		currentState = STATE_CURRENT_OVERLOAD;
		hctrl->pwm_status = PWM_DISABLED;
		break;
	}

	case STATE_ERROR:
	{
		currentState = STATE_ERROR;
		hctrl->pwm_status = PWM_DISABLED;
		break;
	}

	default:
	{
		currentState = STATE_IDLE;
		hctrl->pwm_status = PWM_DISABLED;
		break;
	}
	}
}
