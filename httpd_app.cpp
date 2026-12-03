// Copyright 2015-2016 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
#include "esp_http_server.h"
#include "sdkconfig.h"
#include "httpd_firmware.h"
#include "Arduino.h"
#include "vit.h"
#include "DS3231.h"
#include "ADS1115.h"


void SetVITGain(VIT_GAIN gain);
extern PANGEKSAVITStatus pangeksavitStatus;

extern SemaphoreHandle_t vitMutex;

httpd_handle_t control_httpd = NULL;


// GET can have query string comming after ?, eg GET /search?query=esp32&lang=en
esp_err_t parse_get(httpd_req_t *req, char **obuf)
{
	*obuf = NULL;

	char *buf = NULL;

	size_t buf_len = httpd_req_get_url_query_len(req) + 1;
	if (buf_len > 1)
	{
		buf = (char *)malloc(buf_len);
		if (!buf)
		{
			httpd_resp_send_500(req);
			return ESP_FAIL;
		}

		if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK)
		{
			*obuf = buf;
			return ESP_OK;
		}

		// fail
		free(buf);
	}

	httpd_resp_send_404(req);

	return ESP_FAIL;
}


esp_err_t parse_post(httpd_req_t *req, char **obuf)
{
	*obuf = NULL;

	size_t buf_len = req->content_len + 1;

	if (req->content_len == 0)
	{
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Empty POST body");
		return ESP_FAIL;
	}

	char *buf = (char *)malloc(buf_len);
	if (!buf)
	{
		httpd_resp_send_500(req);
		return ESP_FAIL;
	}

	size_t received = 0;
	while (received < req->content_len)
	{
		int ret = httpd_req_recv(req,
			buf + received,
			req->content_len - received);

		if (ret <= 0)
		{
			free(buf);
			httpd_resp_send_500(req);
			return ESP_FAIL;
		}

		received += ret;
	}

	buf[received] = '\0';
	*obuf = buf;

	return ESP_OK;
}



// POST /settime
static esp_err_t settime_handler(httpd_req_t *req)
{
	char date_time[32];

	// Check request body size
	if (req->content_len <= 0 || req->content_len >= sizeof(date_time))
	{
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid date/time length");
		return ESP_OK;
	}

	// Receive the complete request body
	int received = 0;
	while (received < req->content_len)
	{
		int ret = httpd_req_recv( req, date_time + received, req->content_len - received );

		if (ret <= 0)
		{
			httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to receive date/time");
			return ESP_OK;
		}

		received += ret;
	}

	// Null-terminate the string
	date_time[received] = '\0';

	// Pass the received string to the DS3231 driver
	DS3231& rtc = DS3231::getInstance();

	if (rtc.SetTime(date_time))
		httpd_resp_sendstr(req, "OK");
	else
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid date/time");

	return ESP_OK;
}

// POST /startMonitoring
static esp_err_t startMonitoring_handler(httpd_req_t* req)
{
	char gasIdxStr[8];
	char *buf = NULL;

	if (parse_post(req, &buf) != ESP_OK)
		return ESP_FAIL;

	if (httpd_query_key_value(buf, "gasIdx", gasIdxStr, sizeof(gasIdxStr)) != ESP_OK)
	{
		free(buf);
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing gasIdx");

		return ESP_FAIL;
	}

	free(buf);

	if (gasIdxStr[0] == '\0')
	{
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid gasIdx");
		return ESP_FAIL;
	}

	int gasIdx = atoi(gasIdxStr);
	log_i("Selected gas index: %ld", gasIdx);

	if (gasIdx < 0 || gasIdx > 6)
	{
		httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid gasIdx");
		return ESP_FAIL;
	}


	xSemaphoreTake(vitMutex, portMAX_DELAY);

		pangeksavitStatus.bMonitoringInProgress = true;
		pangeksavitStatus.gasIdx = gasIdx;
	
		SetVITGain(VIT_GAIN_X1);

	xSemaphoreGive(vitMutex);

	httpd_resp_sendstr(req, "OK");

	return ESP_OK;
}

// POST /stopMonitoring
static esp_err_t stopMonitoring_handler(httpd_req_t* req)
{
	xSemaphoreTake(vitMutex, portMAX_DELAY);

		pangeksavitStatus.bMonitoringInProgress = false;

		SetVITGain(VIT_GAIN_X0);

	xSemaphoreGive(vitMutex);

	httpd_resp_sendstr(req, "OK");

	return ESP_OK;
}

// GET /status
static esp_err_t status_handler(httpd_req_t *req)
{
	DS3231& rtc = DS3231::getInstance();
	ADS1115& adc = ADS1115::getInstance();
	
	char* json_response = (char*)ps_malloc(2048);

		char *p = json_response;
		*p++ = '{';

		p += sprintf(p, "\"VIT_monitoringInProgress\":%d,", (int)pangeksavitStatus.bMonitoringInProgress);
		p += sprintf(p, "\"VIT_gain\":%d,",					(int)pangeksavitStatus.vit_gain);
		p += sprintf(p, "\"SD_bPresent\":%d,",				(int)pangeksavitStatus.bSDcardPresent);
		p += sprintf(p, "\"RTC_bOnline\":%d,",				(int)rtc.bOnline);
		p += sprintf(p, "\"RTC_bTimeIsGood\":%d,",			(int)rtc.bTimeIsGood);
		p += sprintf(p, "\"RTC_fTemperature\":%f,",			pangeksavitStatus.fRTCtemperature);
		p += sprintf(p, "\"RTC_strDateTime\":%s,",			pangeksavitStatus.strRTCdateTime.c_str());
		p += sprintf(p, "\"ADS_bOnline\":%d,",				(int)adc.bOnline);
		p += sprintf(p, "\"ADS_fVoltage\":%f",				pangeksavitStatus.fADCVoltage);

		*p++ = '}';
		*p++ = 0;		// end of the string

		httpd_resp_set_type(req, "application/json");
		httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

		esp_err_t res = httpd_resp_send(req, json_response, strlen(json_response));

	free(json_response);

	return res;
}

// GET /reboot
esp_err_t reboot_handler(httpd_req_t *req)
{
	log_i("Reboot request received");

	httpd_resp_sendstr(req, "Rebooting...");

	ESP.restart();

	return ESP_OK;
}

//=============================================================================

void startControlServer()
{
	httpd_config_t config = HTTPD_DEFAULT_CONFIG();
	config.max_uri_handlers = 14;

	httpd_uri_t ctrl_index_uri = {
		.uri = "/",
		.method = HTTP_GET,
		.handler = index_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_startMonitoring_uri = {
		.uri = "/startmonitoring",
		.method = HTTP_POST,
		.handler = startMonitoring_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_stopMonitoring_uri = {
		.uri = "/stopmonitoring",
		.method = HTTP_POST,
		.handler = stopMonitoring_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_settime_uri = {
		.uri = "/settime",
		.method = HTTP_POST,
		.handler = settime_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_status_uri = {
		.uri = "/status",
		.method = HTTP_GET,
		.handler = status_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t get_offsets90640_uri = {
		.uri = "/get_offsets90640",
		.method = HTTP_GET,
		.handler = mlx90640_get_offsets_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_uploadserver_uri = {
		.uri = "/uploadserver",
		.method = HTTP_POST,
		.handler = uploadserver_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	httpd_uri_t ctrl_reboot_uri = {
		.uri = "/reboot",
		.method = HTTP_GET,
		.handler = reboot_handler,
		.user_ctx = NULL
#ifdef CONFIG_HTTPD_WS_SUPPORT
		,
		.is_websocket = true,
		.handle_ws_control_frames = false,
		.supported_subprotocol = NULL
#endif
	};

	log_i("Starting web server on port: '%d'", config.server_port);
	if (httpd_start(&control_httpd, &config) == ESP_OK)
	{
		httpd_register_uri_handler(control_httpd, &ctrl_index_uri);
		httpd_register_uri_handler(control_httpd, &ctrl_uploadserver_uri);
		httpd_register_uri_handler(control_httpd, &ctrl_reboot_uri);

		httpd_register_uri_handler(control_httpd, &ctrl_settime_uri);
		httpd_register_uri_handler(control_httpd, &ctrl_startMonitoring_uri);
		httpd_register_uri_handler(control_httpd, &ctrl_stopMonitoring_uri);
		httpd_register_uri_handler(control_httpd, &ctrl_status_uri);
	}
}


