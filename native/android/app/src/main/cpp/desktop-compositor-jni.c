/* SPDX-License-Identifier: Apache-2.0 */
#include <jni.h>
#include <stdint.h>
#include <stddef.h>
#include "desktop-compositor-host-abi-v1.h"
#include "desktop-compositor-wire-abi-v1.h"

JNIEXPORT jint JNICALL
Java_id_nusantara_mobile_NativeDesktopCompositor_nativeAbiVersion(JNIEnv *env, jclass type)
{
    (void)env;
    (void)type;
    return (jint)nusantara_arm64_desktop_host_abi_version_v1();
}

JNIEXPORT jintArray JNICALL
Java_id_nusantara_mobile_NativeDesktopCompositor_nativeExecute(
    JNIEnv *env, jclass type, jobject pixel_buffer, jint width, jint height,
    jint stride_bytes, jint pixel_format, jobject wire_buffer, jint command_count)
{
    void *pixels;
    void *wire;
    jlong pixel_capacity;
    jlong wire_capacity;
    size_t processed = 0u;
    size_t written = 0u;
    nusantara_arm64_desktop_host_status_t status;
    jint values[3];
    jintArray result;
    (void)type;

    if (pixel_buffer == NULL || wire_buffer == NULL || width <= 0 ||
        height <= 0 || stride_bytes <= 0 || command_count < 0 ||
        command_count > (jint)NUSANTARA_ARM64_DESKTOP_HOST_MAX_COMMANDS) {
        status = NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT;
        goto respond;
    }
    pixels = (*env)->GetDirectBufferAddress(env, pixel_buffer);
    wire = (*env)->GetDirectBufferAddress(env, wire_buffer);
    pixel_capacity = (*env)->GetDirectBufferCapacity(env, pixel_buffer);
    wire_capacity = (*env)->GetDirectBufferCapacity(env, wire_buffer);
    if (pixels == NULL || pixel_capacity < 0 || wire_capacity < 0) {
        status = NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT;
        goto respond;
    }
    if ((uint64_t)wire_capacity != (uint64_t)(uint32_t)command_count *
            (uint64_t)NUSANTARA_ARM64_DESKTOP_WIRE_RECORD_SIZE) {
        status = NUSANTARA_ARM64_DESKTOP_HOST_WIRE_ERROR;
        goto respond;
    }
    status = nusantara_arm64_desktop_host_execute_v1(
        (uint8_t *)pixels, (uint64_t)pixel_capacity,
        (uint32_t)width, (uint32_t)height, (uint32_t)stride_bytes,
        (uint32_t)pixel_format, (const uint8_t *)wire,
        (size_t)wire_capacity, (size_t)command_count, &processed, &written);

respond:
    values[0] = (jint)status;
    values[1] = processed > 2147483647u ? 2147483647 : (jint)processed;
    values[2] = written > 2147483647u ? 2147483647 : (jint)written;
    result = (*env)->NewIntArray(env, 3);
    if (result != NULL) (*env)->SetIntArrayRegion(env, result, 0, 3, values);
    return result;
}
