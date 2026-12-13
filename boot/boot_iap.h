/**
 * \file boot_iap.h
 * \brief 串口 IAP(应用升级)接口
 */
#ifndef PHY6222_BOOT_IAP_H
#define PHY6222_BOOT_IAP_H

#include <stdint.h>

/** \brief IAP 返回值 */
typedef enum
{
    IAP_OK = 0,             /**< 升级完成且校验通过 */
    IAP_ERR_TIMEOUT,        /**< 等待数据超时 */
    IAP_ERR_PARAM,          /**< 长度/地址参数非法 */
    IAP_ERR_FLASH,          /**< 擦除或写入失败 */
    IAP_ERR_CRC,            /**< 升级后 CRC 校验失败 */
} iap_result_t;

/**
 * \brief 初始化 IAP 使用的 UART 接收通道
 * \param None
 * \return None
 */
void boot_iap_init(void);

/**
 * \brief 在指定时间内等待主机发送升级请求('U')
 * \param timeout_ms 等待时间(毫秒)
 * \return 1 收到请求,0 超时
 */
int boot_iap_wait_request(uint32_t timeout_ms);

/**
 * \brief 进入 IAP:接收镜像并写入 Flash
 *
 * 协议见 docs/iap_protocol.md;成功返回 IAP_OK,调用方随后跳转 APP。
 * \param None
 * \return iap_result_t
 */
iap_result_t boot_iap_run(void);

#endif /* PHY6222_BOOT_IAP_H */
