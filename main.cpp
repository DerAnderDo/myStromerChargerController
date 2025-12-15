#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

//#define DEBUG 1 // uncomment for local testing

using json = nlohmann::json;

// Mostly generated code with chatgpt

// --------------------------------
// Write callback for libcurl
// --------------------------------
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// --------------------------------
// Perform a GET request and return response as string
// --------------------------------
std::string httpGet(const std::string& url) {
    CURL* curl = curl_easy_init();
    std::string response;

    if (!curl) return "";

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        std::cerr << "HTTP GET failed: " << curl_easy_strerror(res) << std::endl;
        response = "";
    }

    curl_easy_cleanup(curl);
    return response;
}

// --------------------------------
// Main loop
// --------------------------------
int main(int argc, char* argv[]) {
	// Check if IP is passed
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <IP_ADDRESS>" << std::endl;
        return 1;
    }
    std::string ipAddress = argv[1];
	
    curl_global_init(CURL_GLOBAL_DEFAULT);

	const std::string mainUrl = "http://" + ipAddress + "/report";
    const std::string secondaryUrl = "http://" + ipAddress + "/relay?state=0";

    while (true) {

        // 1. Perform first GET
        //std::cout << "Requesting: " << mainUrl << std::endl;
        std::string data = httpGet(mainUrl);

        if (!data.empty()) {
            try {
                // 2. Parse JSON
                json parsed = json::parse(data);

                // expect { "power": 150 }
                double power = 0;
                if (parsed.contains("power") && parsed["power"].is_number_float()) {
                    power = parsed["power"];
                }
                else
                {
					std::cout << "Power field missing!" << std::endl;
					continue;
				}
                
                bool relayState = false;
                if (parsed.contains("relay") && parsed["relay"].is_boolean()) {
                    relayState = parsed["relay"];
                }
                
#ifdef DEBUG
                std::cout << "power = " << power 
                << " relay = " << relayState 
                << std::endl;
#endif

                // 3. If true, perform secondary action
                if (power < 120
                && power > 20
                && relayState == true) 
                {
                    std::cout << "Power: " << power << "switching off!" << std::endl;
                    std::string result = httpGet(secondaryUrl);
                }

            } catch (std::exception& e) {
                std::cerr << "JSON parsing failed: " << e.what() << std::endl;
            }
        }

        // 4. Sleep 30 seconds
        //std::cout << "Sleeping 30 seconds..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(30));
    }

    curl_global_cleanup();
    return 0;
}

// notes
// compile using: g++ "%f" -o "%e" -lcurl -std=c++17
// install following dependencies:
// sudo apt install nlohmann-json3-dev libcurl4-openssl-dev
