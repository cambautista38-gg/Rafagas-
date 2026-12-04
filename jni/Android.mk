LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE    := M16Burst
LOCAL_SRC_FILES := main.cpp
# AML_INC is passed by the workflow (folder that contains the "mod" directory).
# The AML helper sources (logger, config...) must be compiled into the mod too.
LOCAL_SRC_FILES += $(wildcard $(AML_INC)/mod/*.cpp)
LOCAL_C_INCLUDES += $(AML_INC)
LOCAL_LDLIBS    := -llog
LOCAL_CPPFLAGS  += -std=c++17 -O2

include $(BUILD_SHARED_LIBRARY)
