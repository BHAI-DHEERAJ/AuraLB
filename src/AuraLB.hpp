#pragma once
#include <Windows.h>
#include <Features/Configs/PreferenceManager.hpp>
#include "spdlog/logger.h"
//
// Created by vastrakai on 6/24/2024.
//


class AuraLB {
public:
    /* Fields */
    static inline HMODULE mModule;
    static inline bool mInitialized = false;
    static inline bool mRequestEject = false;
    static inline bool mWelcomePending = false; // inject toast still to be queued
    static inline int64_t mLastTick = 0;
    static inline std::shared_ptr<spdlog::logger> console;
    static inline std::shared_ptr<Preferences> Prefs;
    static inline std::string sHWID;
    static inline std::thread mThread;

    /* GAME FIELDS */ // GDK MOMENT
    static inline HWND GameWindow;
    static inline bool mReadyWindow = false; // taitor ukaeru yatu (gay)


    /* Functions */
    static void init(HMODULE hModule);
    // The real init, it is called by init() which catches the exceptions that
    // it can throw.
    static void initInternal(HMODULE hModule);
    static void shutdownThread();
};