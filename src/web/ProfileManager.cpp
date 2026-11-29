//
// Copyright (c) Dmitry Akulov. All rights reserved.
//
// Repository info:     https://github.com/pink0D/M5Bluepad
// Contact information: pink0D.github@gmail.com
//
// Licensed under the MIT license. See LICENSE file in the project root for details.
//

#include "ProfileManager.h"
#include "ConfigComponent.h"

#include <FS.h>
#include <LittleFS.h>

namespace bluepadhub::web {

    /*
    STATIC MEMBERS
    */

    String ProfileManager::getActiveProfileDirectory() {

        return String("/config/profiles/") + String(activeProfile.c_str());
    }

    void ProfileManager::createDefaultProfile() {

        ConfigComponent::createDirectory("/config/profiles");
        ConfigComponent::createDirectory("/config/profiles/Default");
    }

    /*
    INSTANCE METHODS
    */

    void ProfileManager::loadDefaultSettings() {

        ConfigComponent::initFS();

        // ensure Default profile always exists
        createDefaultProfile();

        activeProfile = "Default";
    }

    void ProfileManager::applySettings() {

        // ensure Default profile always exists - create new empty dir it was just deleted
        createDefaultProfile();       

        auto callback = [](ConfigComponent* comp) {
            // reload components which support profiles
            if (comp->hasProfiles()) {
                comp->reload();
            }
        };        

        ConfigComponent::iterateComponents(callback);
    }
  
    bool ProfileManager::loadSettingsFromJson(JsonDocument &json) {

        activeProfile = "Default";
        
        JsonArray profiles = json["profiles"].as<JsonArray>();

        for (JsonObject profile : profiles) {

            std::string name = profile["name"].as<std::string>();
            std::string name_new = profile["name_new"].as<std::string>();

            bool active_flag = profile["active"];
            bool delete_flag = profile["delete"];
            bool rename_flag = profile["rename"];

            std::string dir =       "/config/profiles/" + name;                       
            std::string dir_new =   "/config/profiles/" + name_new;                       

            if (active_flag) {
                activeProfile = name;
            }

            if (delete_flag) {

                ConfigComponent::removeDirectoryRecursive(dir);

                if (activeProfile == name)
                    activeProfile = "Default";

            } else if (rename_flag) {

                LittleFS.rename(dir.c_str(), dir_new.c_str());
                activeProfile = name_new;

            } else {
                ConfigComponent::createDirectory(dir.c_str());
            }
        }

        return true;
    }

    JsonDocument ProfileManager::saveSettingsToJson() {

        JsonDocument json;       
        JsonArray profiles = json["profiles"].to<JsonArray>();        

        File profilesRoot = LittleFS.open("/config/profiles");

        if (!profilesRoot || !profilesRoot.isDirectory()) {
            
            Serial.println("Failed to open profiles directory or path is not a directory");

        } else {

            File entry = profilesRoot.openNextFile();
            while (entry) {
                if (entry.isDirectory()) {

                    std::string profileName = entry.name();
                    bool active_flag = (profileName.compare(activeProfile) == 0);

                    JsonObject item = profiles.add<JsonObject>();

                    item["name"] = profileName;
                    item["active"] = active_flag;

                }
                entry.close();
                entry = profilesRoot.openNextFile();
            }
            profilesRoot.close();
        }

        return json;
    }


}