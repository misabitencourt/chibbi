#pragma once

/* serial_init() must be called before these functions. */

/* If no Wi-Fi settings are saved, asks for them over serial and saves them. */
void wifi_configure(void);

/*
 * Connects using the saved settings and blocks until an IP address is obtained.
 * Later disconnections are retried in the background. Call only once.
 */
void wifi_connect(void);
