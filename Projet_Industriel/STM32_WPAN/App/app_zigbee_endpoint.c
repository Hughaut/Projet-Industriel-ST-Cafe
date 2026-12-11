/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : app_zigbee_endpoint.c
  * Description        : Zigbee Application to manage endpoints and these clusters.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include <assert.h>
#include <stdint.h>

#include "app_common.h"
#include "app_conf.h"
#include "log_module.h"
#include "app_entry.h"
#include "app_zigbee.h"
#include "dbg_trace.h"
#include "ieee802154_enums.h"
#include "mcp_enums.h"

#include "stm32_lpm.h"
#include "stm32_rtos.h"
#include "stm32_timer.h"
#include "stm32_lpm_if.h"

#include "zigbee.h"
#include "zigbee.nwk.h"
#include "zigbee.security.h"

/* Private includes -----------------------------------------------------------*/
#include "zcl/zcl.h"

/* USER CODE BEGIN PI */
extern float Balance_Read(void);          /* définie dans main.cpp */
/* USER CODE END PI */

/* Private defines -----------------------------------------------------------*/
#define APP_ZIGBEE_CHANNEL                15u
#define APP_ZIGBEE_CHANNEL_MASK           ( 1u << APP_ZIGBEE_CHANNEL )
#define APP_ZIGBEE_TX_POWER               ((int8_t) 0)    /* TX-Power is at 0 dBm by default. */

#define APP_ZIGBEE_ENDPOINT               1u
#define APP_ZIGBEE_PROFILE_ID             ZCL_PROFILE_HOME_AUTOMATION
#define APP_ZIGBEE_DEVICE_ID              ZCL_DEVICE_ONOFF_SWITCH

/* USER CODE BEGIN PD */
#define COORD_ENDPOINT        1u          /* endpoint du coordinateur */
#define ATTR_PRESENT_VALUE    0x0055u
#define POIDS_SEUIL           100.0f
#define POIDS_HYSTERESIS      10.0f
#define PERIODE_MESURE_MS     5000u
#define CFG_TASK_BALANCE      CFG_TASK_ZIGBEE_APP1
/* USER CODE END PD */

// -- Redefine Clusters to better code read --

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private constants ---------------------------------------------------------*/
/* USER CODE BEGIN PC */

/* USER CODE END PC */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
static struct ZbZclClusterT *pstPoids;    /* Analog Input : poids en g */
static struct ZbZclClusterT *pstAlerte;   /* Binary Input : plus de café */
static UTIL_TIMER_Object_t   stTimerBalance;

static const struct ZbZclAttrT astAttrPoids[] = {
  { .attributeId = ATTR_PRESENT_VALUE, .dataType = ZCL_DATATYPE_FLOATING_SINGLE,
    .flags = ZCL_ATTR_FLAG_REPORTABLE, .reporting = { .interval_min = 1, .interval_max = 61 } },
};
static const struct ZbZclAttrT astAttrAlerte[] = {
  { .attributeId = ATTR_PRESENT_VALUE, .dataType = ZCL_DATATYPE_BOOLEAN,
    .flags = ZCL_ATTR_FLAG_REPORTABLE, .reporting = { .interval_min = 0, .interval_max = 61 } },
};

static struct ZbZclClusterT *CreerCluster(enum ZbZclClusterIdT id, const struct ZbZclAttrT *attr)
{
  struct ZbZclClusterT *c = ZbZclClusterAlloc(stZigbeeAppInfo.pstZigbee, sizeof(struct ZbZclClusterT),
                                              id, APP_ZIGBEE_ENDPOINT, ZCL_DIRECTION_TO_SERVER);
  assert(c != NULL);
  if (ZbZclAttrAppendList(c, attr, 1) != ZCL_STATUS_SUCCESS ||
      ZbZclClusterAttach(c) != ZCL_STATUS_SUCCESS ||
      !ZbZclClusterEndpointRegister(c))
  {
    printf("Erreur creation cluster 0x%04X\r\n", id);
  }
  return c;
}
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/

/* USER CODE BEGIN PFP */
static void Balance_Task(void);
static void Balance_TimerCallback(void *arg);
static void Lier(uint16_t clusterId);
/* USER CODE END PFP */

/* Functions Definition ------------------------------------------------------*/

/**
 * @brief  Zigbee application initialization
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_ApplicationInit(void)
{
  LOG_INFO_APP( "ZIGBEE Application Init" );

  /* Initialization of the Zigbee stack */
  APP_ZIGBEE_Init();

  /* Configure Application Form/Join parameters : Startup, Persistence and Start with/without Form/Join */
  stZigbeeAppInfo.eStartupControl = ZbStartTypeJoin;
  stZigbeeAppInfo.bPersistNotification = false;
  stZigbeeAppInfo.bNwkStartup = true;

  /* USER CODE BEGIN APP_ZIGBEE_ApplicationInit */
  UTIL_SEQ_RegTask(1u << CFG_TASK_BALANCE, UTIL_SEQ_RFU, Balance_Task);
  UTIL_TIMER_Create(&stTimerBalance, PERIODE_MESURE_MS, UTIL_TIMER_PERIODIC, Balance_TimerCallback, NULL);
  /* USER CODE END APP_ZIGBEE_ApplicationInit */

  /* Initialize Zigbee stack layers */
  APP_ZIGBEE_StackLayersInit();
}

/**
 * @brief  Zigbee application start
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_ApplicationStart( void )
{
  /* USER CODE BEGIN APP_ZIGBEE_ApplicationStart */
	Lier(ZCL_CLUSTER_ANALOG_INPUT_BASIC);
	Lier(ZCL_CLUSTER_BINARY_INPUT_BASIC);
	UTIL_TIMER_Start(&stTimerBalance);
  /* USER CODE END APP_ZIGBEE_ApplicationStart */

#if ( CFG_LPM_LEVEL != 0)
  /* Authorize LowPower now */
  UTIL_LPM_SetMaxMode( 1 << CFG_LPM_APP, UTIL_LPM_MAX_MODE );
#endif /* CFG_LPM_LEVEL */
}

/**
 * @brief  Configure Zigbee application endpoints
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_ConfigEndpoints(void)
{
  struct ZbApsmeAddEndpointReqT   stRequest;
  struct ZbApsmeAddEndpointConfT  stConfig;
  /* USER CODE BEGIN APP_ZIGBEE_ConfigEndpoints1 */

  /* USER CODE END APP_ZIGBEE_ConfigEndpoints1 */

  /* Add EndPoint */
  memset( &stRequest, 0, sizeof( stRequest ) );
  memset( &stConfig, 0, sizeof( stConfig ) );

  stRequest.profileId = APP_ZIGBEE_PROFILE_ID;
  stRequest.deviceId = APP_ZIGBEE_DEVICE_ID;
  stRequest.endpoint = APP_ZIGBEE_ENDPOINT;
  ZbZclAddEndpoint( stZigbeeAppInfo.pstZigbee, &stRequest, &stConfig );
  assert( stConfig.status == ZB_STATUS_SUCCESS );

  /* USER CODE BEGIN APP_ZIGBEE_ConfigEndpoints2 */
  pstPoids  = CreerCluster(ZCL_CLUSTER_ANALOG_INPUT_BASIC, astAttrPoids);
  pstAlerte = CreerCluster(ZCL_CLUSTER_BINARY_INPUT_BASIC, astAttrAlerte);
  /* USER CODE END APP_ZIGBEE_ConfigEndpoints2 */
}

/**
 * @brief  Set Group Addressing mode (if used)
 * @param  None
 * @retval 'true' if Group Address used else 'false'.
 */
bool APP_ZIGBEE_ConfigGroupAddr( void )
{
  /* Not used */

  return false;
}

/**
 * @brief  Return the Startup Configuration
 * @param  pstConfig  Configuration structure to fill
 * @retval None
 */
void APP_ZIGBEE_GetStartupConfig( struct ZbStartupT * pstConfig )
{
  /* Attempt to join a zigbee network */
  ZbStartupConfigGetProDefaults( pstConfig );

  /* Using the default HA preconfigured Link Key */
  memcpy( pstConfig->security.preconfiguredLinkKey, sec_key_ha, ZB_SEC_KEYSIZE );

  /* Setting up additional startup configuration parameters */
  pstConfig->startupControl = stZigbeeAppInfo.eStartupControl;
  pstConfig->channelList.count = 1;
  pstConfig->channelList.list[0].page = 0;
  pstConfig->channelList.list[0].channelMask = APP_ZIGBEE_CHANNEL_MASK;

  /* Set the TX-Power */
  if ( APP_ZIGBEE_SetTxPower( APP_ZIGBEE_TX_POWER ) == false )
  {
    LOG_ERROR_APP( "Switching to %d dB failed.", APP_ZIGBEE_TX_POWER );
    return;
  }

  /* USER CODE BEGIN APP_ZIGBEE_GetStartupConfig */

  /* USER CODE END APP_ZIGBEE_GetStartupConfig */
}

/**
 * @brief  Manage a New Device on Network (called only if Coord or Router).
 * @param  iShortAddress      Short Address of new Device
 * @param  dlExtendedAddress  Extended Address of new Device
 * @param  cCapability        Capability of new Device
 * @retval Group Address
 */
void APP_ZIGBEE_SetNewDevice( uint16_t iShortAddress, uint64_t dlExtendedAddress, uint8_t cCapability )
{
  LOG_INFO_APP( "New Device (%d) on Network : with Extended ( " LOG_DISPLAY64() " ) and Short ( 0x%04X ) Address.", cCapability, LOG_NUMBER64( dlExtendedAddress ), iShortAddress );

  /* USER CODE BEGIN APP_ZIGBEE_SetNewDevice */

  /* USER CODE END APP_ZIGBEE_SetNewDevice */
}

/**
 * @brief  Print application information to the console
 * @param  None
 * @retval None
 */
void APP_ZIGBEE_PrintApplicationInfo(void)
{
  LOG_INFO_APP( "**********************************************************" );
  LOG_INFO_APP( "Network config : CENTRALIZED END DEVICE" );

  /* USER CODE BEGIN APP_ZIGBEE_PrintApplicationInfo1 */

  /* USER CODE END APP_ZIGBEE_PrintApplicationInfo1 */
  LOG_INFO_APP( "Channel used: %d.", APP_ZIGBEE_CHANNEL );

  APP_ZIGBEE_PrintGenericInfo();

  LOG_INFO_APP( "Clusters allocated are:" );

  /* USER CODE BEGIN APP_ZIGBEE_PrintApplicationInfo2 */

  /* USER CODE END APP_ZIGBEE_PrintApplicationInfo2 */

  LOG_INFO_APP( "**********************************************************" );
}

/* USER CODE BEGIN FD_LOCAL_FUNCTIONS */
static void Balance_Task(void)
{
  static bool bAlerte = false;
  float poids = Balance_Read();
  uint8_t buf[4];

  if (poids < POIDS_SEUIL)                          bAlerte = true;
  else if (poids > POIDS_SEUIL + POIDS_HYSTERESIS)  bAlerte = false;

  memcpy(buf, &poids, sizeof(buf));                 /* float little-endian */
  (void)ZbZclAttrWrite(pstPoids, NULL, ATTR_PRESENT_VALUE, buf, sizeof(buf), ZCL_ATTR_WRITE_FLAG_FORCE);
  (void)ZbZclAttrIntegerWrite(pstAlerte, ATTR_PRESENT_VALUE, bAlerte ? 1 : 0);

  printf("Poids : %d g, alerte : %d\r\n", (int)poids, bAlerte);
}

static void Balance_TimerCallback(void *arg)
{
  UNUSED(arg);
  UTIL_SEQ_SetTask(1u << CFG_TASK_BALANCE, CFG_SEQ_PRIO_1);
}

/* Liaison (binding) vers le coordinateur : les rapports lui seront envoyés */
static void Lier(uint16_t clusterId)
{
  struct ZbApsmeBindReqT  req;
  struct ZbApsmeBindConfT conf;

  memset(&req, 0, sizeof(req));
  req.srcExtAddr   = ZbExtendedAddress(stZigbeeAppInfo.pstZigbee);
  req.srcEndpt     = APP_ZIGBEE_ENDPOINT;
  req.clusterId    = clusterId;
  req.dst.mode     = ZB_APSDE_ADDRMODE_EXT;
  req.dst.endpoint = COORD_ENDPOINT;
  ZbApsGet(stZigbeeAppInfo.pstZigbee, ZB_APS_IB_ID_TRUST_CENTER_ADDRESS,
           &req.dst.extAddr, sizeof(req.dst.extAddr));
  ZbApsmeBindReq(stZigbeeAppInfo.pstZigbee, &req, &conf);
  printf("Binding 0x%04X : status 0x%02X\r\n", clusterId, conf.status);
}
/* USER CODE END FD_LOCAL_FUNCTIONS */
