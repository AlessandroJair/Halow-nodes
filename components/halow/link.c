#include "link.h"

static const char *TAG = "Link";

bool connection_lost = false;

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg){

    if(link_state==MMWLAN_LINK_DOWN) connection_lost = true;

    if (link_state==MMWLAN_LINK_UP){
        struct mmosal_semb *link_up_semaphore = (struct mmosal_semb *)arg;
        bool ok = mmosal_semb_give(link_up_semaphore);
        if(ok!=true){
            ESP_LOGI(TAG, "Failed to give link_up_semaphore");
            connection_lost = true;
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
        connection_lost = true;
    }else if (sta_state==2)
    {
        connection_lost = false;
    }
    
}