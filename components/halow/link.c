#include "link.h"

static const char *TAG = "Link";

volatile bool link_is_up = false;
volatile bool gateway_connected = false;

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg){

    if(link_state==MMWLAN_LINK_DOWN) {
        link_is_up = false;
        gateway_connected = false;
    }else if (link_state==MMWLAN_LINK_UP){
        struct mmosal_semb *link_up_semaphore = (struct mmosal_semb *)arg;
        link_is_up = true;
        mmosal_semb_give(link_up_semaphore);
    }
}

void status_handler(enum mmwlan_sta_state sta_state) {
    const char *sta_state_desc[] = {
        "DISABLED",
        "CONNECTING",
        "CONNECTED",
    };

    ESP_LOGI(TAG, "STA state changed to: %s",
             (unsigned)sta_state < sizeof(sta_state_desc) / sizeof(sta_state_desc[0])
                 ? sta_state_desc[sta_state] : "UNKNOWN");
    if(sta_state==0){
        gateway_connected = false;
    }else if (sta_state==2)
    {
        gateway_connected = true;
        mmosal_semb_give(gateway_connected_semaphore);
    }
    
}

static bool mac_address_is_valid(const uint8_t mac[6])
{
    for (int i = 0; i < 6; i++)
    {
        if (mac[i] != 0)
        {
            return true;
        }
    }

    return false;
}

bool halow_transport_is_link_up(void){
    if(link_is_up && gateway_connected && mac_address_is_valid(MAC_ADDRESS.DESTINATION_MAC_ADDRESS)){
        return true;
    }
    return false;
}