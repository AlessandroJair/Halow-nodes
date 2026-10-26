#include "link.h"

static const char *TAG = "Link";

bool link_is_up = false;
bool gateway_found = false;

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg){

    if(link_state==MMWLAN_LINK_DOWN) link_is_up = false;

    if (link_state==MMWLAN_LINK_UP){
        struct mmosal_semb *link_up_semaphore = (struct mmosal_semb *)arg;
        bool ok = mmosal_semb_give(link_up_semaphore);
        link_is_up = true;
        if(ok!=true){
            ESP_LOGI(TAG, "Failed to give link_up_semaphore");
            link_is_up = false;
        }
    }
}

void status_handler(enum mmwlan_sta_state sta_state) {
    const char *sta_state_desc[] = {
        "DISABLED",
        "CONNECTING",
        "CONNECTED",
    };

    ESP_LOGI(TAG, "STA state changed to: %s", sta_state_desc[sta_state]);
    if(sta_state==0){
        gateway_found = false;
    }else if (sta_state==2)
    {
        gateway_found = true;
        mmosal_semb_give(gateway_connected_semaphore);
    }
    
}