#include <stdio.h>
#include <stdlib.h>
#include "control/motor.h"
#include "control/control.h"
#include "main.h"
#include "tim.h"

#define PWM_RAMP_STEP 2

h_motor_t h_motor1;

/* Init */
/* Init */
HAL_StatusTypeDef motorInit(h_motor_t *motor,
		TIM_HandleTypeDef* htim,
		uint32_t channels,
		float k, float vmax, float speed_max){

	motor->htim = htim;
	motor->channels = channels;
	motor->k = k;
	motor->vmax = vmax;
	motor->speed_max = speed_max;

	motor->speed_target = 0;
	motor->duty = 0.5 + motor->speed_target / (2 * motor->speed_max);

	motor->ccr = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;
	motor->ccr_target = __HAL_TIM_GET_AUTORELOAD(motor->htim) / 2;

	motor->started = 0;

	//shellAdd(&hshell1, "setMotorDuty", motorShellSetDuty, "Set instant duty cycle");
	//shellAdd(&hshell1, "setMotorRPM", motorShellSetRPM, "Set instant RPM Target");
	//shellAdd(&hshell1, "setMotorStart", motorShellStart, "Start PWM");
	//shellAdd(&hshell1, "setMotorStop", motorShellStop, "Stop PWM");
	shellAdd(&hshell1, "SET_CCR", motorShellSetCCR, "Set CCR");
	shellAdd(&hshell1, "start", motorShellStart, "Start PWM at 50%");
	shellAdd(&hshell1, "stop", motorShellStop, "Stop PWM");
	shellAdd(&hshell1, "speed", motorShellSpeed, "Set speed XXXX/PWM_MAX with ramp");

	return HAL_OK;
}


/* RPM -> duty */
HAL_StatusTypeDef motorSetSpeed(h_motor_t *motor, float rpm){

	if(rpm > motor->speed_max) rpm = motor->speed_max;
	if(rpm < -motor->speed_max) rpm = -motor->speed_max;

	motor->speed_target = rpm;

	motor->duty = 0.5 + (0.5 * rpm / motor->speed_max);

	motorUpdate(motor);

	return HAL_OK;
}


HAL_StatusTypeDef motorSetDutyCycle(h_motor_t *motor, float duty){
	if(duty > 1) duty = 1;
	if(duty < 0) duty = 0;

	motor->duty = duty;

	motorUpdate(motor);

	return HAL_OK;
}

/* Application PWM */
HAL_StatusTypeDef motorUpdate(h_motor_t *motor){

	uint32_t ARR = __HAL_TIM_GET_AUTORELOAD(motor->htim);
	motor->ccr_target = (uint32_t)(motor->duty * ARR);

	if(motor->ccr_target > ARR - 10) motor->ccr_target = ARR - 10;
	if(motor->ccr_target < 10) motor->ccr_target = 10;

	if (h_control1.loop_status == LOOP_CLOSED){
			motor->ccr = motor->ccr_target;
	}
	if(motor->ccr < motor->ccr_target){
		if(motor->ccr_target - motor->ccr > PWM_RAMP_STEP)
			motor->ccr += PWM_RAMP_STEP;
		else
			motor->ccr = motor->ccr_target;
	}
	else if (motor->ccr > motor->ccr_target){
		if(motor->ccr - motor->ccr_target > PWM_RAMP_STEP)
			motor->ccr -= PWM_RAMP_STEP;
		else
			motor->ccr = motor->ccr_target;
	}

	__HAL_TIM_SET_COMPARE(motor->htim, TIM_CHANNEL_1, motor->ccr);
	__HAL_TIM_SET_COMPARE(motor->htim, TIM_CHANNEL_2, ARR - motor->ccr);

	return HAL_OK;
}

/* Start */
HAL_StatusTypeDef motorStart(h_motor_t *motor){

	uint32_t ARR = __HAL_TIM_GET_AUTORELOAD(motor->htim);
	motor->speed_target = 0;
	motor->duty = 0.5f;
	motor->ccr = ARR / 2;
	motor->ccr_target = ARR / 2;

	motorUpdate(motor);

	HAL_TIM_PWM_Start(motor->htim, TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Start(motor->htim, TIM_CHANNEL_1);

	HAL_TIM_PWM_Start(motor->htim, TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Start(motor->htim, TIM_CHANNEL_2);

	motor->started = 1;

	return HAL_OK;
}

/* Stop */
HAL_StatusTypeDef motorStop(h_motor_t *motor){

	HAL_TIM_PWM_Stop(motor->htim, TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Stop(motor->htim, TIM_CHANNEL_1);

	HAL_TIM_PWM_Stop(motor->htim, TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Stop(motor->htim, TIM_CHANNEL_2);

	motor->speed_target = 0;
	motor->duty = 0.5;

	motor->started = 0;

	return HAL_OK;
}

/* Debug */
HAL_StatusTypeDef motorPrint(h_motor_t *motor){

	printf("Speed: %.2f rpm\tDuty: %.2f\r\n",
			motor->speed_target,
			motor->duty);

	return HAL_OK;
}

int motorShellSetDuty(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	float duty = atof(argv[1]);
	if(duty < 0 || 1 < duty) return 1;

	motorSetSpeed(&h_motor1, (2*duty-1)*h_motor1.speed_max);

	return 0;
}

int motorShellSetRPM(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	float rpm = atof(argv[1]);
	if(rpm < -h_motor1.speed_max || 1 > h_motor1.speed_max) return 1;

	motorSetSpeed(&h_motor1, rpm);

	return 0;
}

int motorShellSetCCR(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;
	int ccr = atoi(argv[1]);

	uint32_t ARR = __HAL_TIM_GET_AUTORELOAD(h_motor1.htim);
	int ccr_max = ARR - 10;
	int ccr_min = 10;

	if(ccr > ccr_max){
		ccr = ccr_max;
	}

	else if(ccr < ccr_min){
		ccr = ccr_min;
	}

	float duty = (float)ccr/(float)ARR;

	h_control1.loop_status = LOOP_OPENED;
	h_control1.pwm_status = PWM_ENABLED;
	h_control1.target = (2 * duty - 1) * h_motor1.speed_max;

	return 0;
}

int motorShellStart(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;

	if(h_control1.loop_status == LOOP_UNDEFINED){
		h_control1.loop_status = LOOP_OPENED;
	}
	h_control1.pwm_status = PWM_ENABLED;
	h_control1.target = 0;

	motorStart(&h_motor1);
	printf("PWM demarrees a 50%% (vitesse nulle)\r\n");

	return 0;
}

int motorShellStop(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 1) return 1;

	h_control1.pwm_status = PWM_DISABLED;
	h_control1.target = 0;

	motorStop(&h_motor1);
	printf("PWM stoppees\r\n");

	return 0;
}

int motorShellSpeed(h_shell_t* h_shell, int argc, char** argv){
	if(argc != 2) return 1;

	int val = atoi(argv[1]);
	uint32_t PWM_MAX = __HAL_TIM_GET_AUTORELOAD(h_motor1.htim) + 1;

	if(val > (int)PWM_MAX){
		val = (int)PWM_MAX;
		printf("Valeur saturee au max : %d\r\n", val);
	}
	else if(val < 0){
		val = 0;
		printf("Valeur saturee au min : 0\r\n");
	}

	float duty = (float)val / (float)PWM_MAX;
	h_control1.loop_status = LOOP_OPENED;
	h_control1.target = (2.0f * duty - 1.0f) * h_motor1.speed_max;

	return 0;
}
