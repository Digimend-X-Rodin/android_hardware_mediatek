/*
 * SPDX-FileCopyrightText: 2024 The Android Open Source Project
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-FileCopyrightText: 2026 The XPerience Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "Audio_ParameterParser"

#include "ParameterParser.h"

#include <android-base/logging.h>
#include <media/AudioParameter.h>
#include <unistd.h>

#include <string>
#include <utility>

namespace vendor::audio::parserservice {

using ::aidl::android::hardware::audio::core::VendorParameter;
using ParameterScope = ::aidl::android::media::audio::IHalAdapterVendorExtension::ParameterScope;
using ScopeType = ::aidl::android::media::audio::IHalAdapterVendorExtension::ScopeType;

::ndk::ScopedAStatus ParameterParser::parseVendorParameterIds(
        const ParameterScope& in_scope, const std::string& in_rawKeys,
        std::vector<std::string>* _aidl_return) {
    LOG(DEBUG) << __func__ << ": scope: " << in_scope.toString() << ", keys: " << in_rawKeys;
    if (!in_rawKeys.empty()) {
        _aidl_return->emplace_back(in_rawKeys);
    }
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus ParameterParser::parseVendorParameters(
        const ParameterScope& in_scope, const std::string& in_rawKeysAndValues,
        std::vector<VendorParameter>* out_syncParameters, std::vector<VendorParameter>*) {
    LOG(DEBUG) << __func__ << ": scope: " << in_scope.toString()
               << ", keys/values: " << in_rawKeysAndValues;
    // MediaTek AIDL audio HAL expects raw legacy "key=value;key=value" strings to be passed
    // as VendorParameter::id to the primary ("default") module, which forwards them to the
    // legacy setParameters() path (e.g. volumeIndex for DSP speech volume).
    if (in_scope.scope == ScopeType::MODULE && in_scope.instanceName == "default" &&
        !in_rawKeysAndValues.empty()) {
        VendorParameter param;
        param.id = in_rawKeysAndValues;
        out_syncParameters->push_back(std::move(param));

        if (in_rawKeysAndValues.find("BinderThread_VIP") != std::string::npos) {
            std::string vipParam = "BinderThread_VIP= " + std::to_string(getpid());
            LOG(INFO) << __func__ << ": scope: " << in_scope.toString()
                      << ", set ParserService VIP, keys/values: " << vipParam;
            VendorParameter parserVip;
            parserVip.id = std::move(vipParam);
            out_syncParameters->push_back(std::move(parserVip));
        }
    }
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus ParameterParser::parseBluetoothA2dpReconfigureOffload(
        const std::string& in_rawValue, std::vector<VendorParameter>*) {
    LOG(DEBUG) << __func__ << ": value: " << in_rawValue;
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus ParameterParser::parseBluetoothLeReconfigureOffload(
        const std::string& in_rawValue, std::vector<VendorParameter>*) {
    LOG(DEBUG) << __func__ << ": value: " << in_rawValue;
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus ParameterParser::processVendorParameters(
        const ParameterScope& in_scope, const std::vector<VendorParameter>& in_parameters,
        std::string* _aidl_return) {
    LOG(DEBUG) << __func__ << ": scope: " << in_scope.toString()
               << ", parameters: " << ::android::internal::ToString(in_parameters);
    if (!in_parameters.empty()) {
        *_aidl_return = in_parameters[0].id;
    }
    return ::ndk::ScopedAStatus::ok();
}

}  // namespace vendor::audio::parserservice
