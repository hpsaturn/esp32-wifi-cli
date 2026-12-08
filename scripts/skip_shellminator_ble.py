# Shellminator v3 compiles its BLE module on every ESP32 target, but some
# toolchains do not provide the Bluetooth stack/headers it needs (for
# instance the ESP32-S2 has no radio for Bluetooth and the ESP32-C6 build
# of the pioarduino platform does not ship BLEDevice.h). This WiFi CLI
# never uses the Shellminator BLE stream, so the file is dropped from those
# environments.
Import("env")

BLE_UNSUPPORTED_ENVS = ("esp32s2", "XIAO_C6")

if env["PIOENV"] in BLE_UNSUPPORTED_ENVS:
    def skip_ble_module(node):
        if "Shellminator-BLE-Stream" in node.srcnode().get_path():
            return None
        return node

    env.AddBuildMiddleware(skip_ble_module)
