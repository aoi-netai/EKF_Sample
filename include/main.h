#ifndef __MAIN_H__
#define __MAIN_H__

/* Configuration for inertialEstimators library */

/* ToF sensor configuration */
#define configTOF_DISABLE 0
#define configUSE_ALT_TOF configTOF_DISABLE

/* Altitude KF loop time configuration */
#define configALTITUDE_KF_LOOP_TIME_S 0.02f
#define configALTITUDE_KF_H_NOISE 20.f          // 100 → 20 (気圧信頼度↑)
#define configALTITUDE_KF_AZ_STATE_NOISE 0.1f   // 0.36 → 0.1
#define configALTITUDE_KF_B_AZ_NOISE 0.15f      // 0.05 → 0.15 (バイアス変動許容)

#endif /* __MAIN_H__ */
