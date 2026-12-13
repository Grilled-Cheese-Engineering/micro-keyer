if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
    print(" ");
    if (USBMode[1]) {
        sendKey(" ");
    }
    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    hasSpace = true;
    if (recordMode) {
        recordArr.pop_back();
        recordArr.push_back(space);
    }
} else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
    critical_section_enter_blocking(&elements_cs);
    print(decodeChar(elements));
    if (USBMode[1]) {
        sendKey(decodeChar(elements));
    }
    critical_section_enter_blocking(&decode_cs);
    decode += decodeChar(elements);
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    elements.clear();
    critical_section_exit(&elements_cs);
    if (recordMode && recordArr.size() > 0) {
        recordArr.push_back(gap);
    }
}




if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
    print(" ");
    if (USBMode[1]) {
        sendKey(" ");
    }
    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    hasSpace = true;
    if (recordMode) {
        recordArr.pop_back();
        recordArr.push_back(space);
    }
} else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
    critical_section_enter_blocking(&elements_cs);
    print(decodeChar(elements));
    if (USBMode[1]) {
        sendKey(decodeChar(elements));
    }
    critical_section_enter_blocking(&decode_cs);
    decode += decodeChar(elements);
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    elements.clear();
    critical_section_exit(&elements_cs);
    if (recordMode && recordArr.size() > 0) {
        recordArr.push_back(gap);
    }
}

if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
    print(" ");
    if (USBMode[1]) {
        sendKey(" ");
    }
    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    hasSpace = true;
    if (recordMode) {
        recordArr.pop_back();
        recordArr.push_back(space);
    }
} else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
    critical_section_enter_blocking(&elements_cs);
    print(decodeChar(elements));
    if (USBMode[1]) {
        sendKey(decodeChar(elements));
    }
    critical_section_enter_blocking(&decode_cs);
    decode += decodeChar(elements);
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    elements.clear();
    critical_section_exit(&elements_cs);
    if (recordMode && recordArr.size() > 0) {
        recordArr.push_back(gap);
    }
}


if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
    print(" ");
    if (USBMode[1]) {
        sendKey(" ");
    }
    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    hasSpace = true;
    if (recordMode) {
        recordArr.pop_back();
        recordArr.push_back(space);
    }
} else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
    critical_section_enter_blocking(&elements_cs);
    print(decodeChar(elements));
    if (USBMode[1]) {
        sendKey(decodeChar(elements));
    }
    critical_section_enter_blocking(&decode_cs);
    decode += decodeChar(elements);
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    elements.clear();
    critical_section_exit(&elements_cs);
    if (recordMode && recordArr.size() > 0) {
        recordArr.push_back(gap);
    }
}


if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
    print(" ");
    if (USBMode[1]) {
        sendKey(" ");
    }
    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    hasSpace = true;
    if (recordMode) {
        recordArr.pop_back();
        recordArr.push_back(space);
    }
} else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
    critical_section_enter_blocking(&elements_cs);
    print(decodeChar(elements));
    if (USBMode[1]) {
        sendKey(decodeChar(elements));
    }
    critical_section_enter_blocking(&decode_cs);
    decode += decodeChar(elements);
    critical_section_exit(&decode_cs);
    if (selected_item == -1) {
        nextdraw = 1;
    }
    elements.clear();
    critical_section_exit(&elements_cs);
    if (recordMode && recordArr.size() > 0) {
        recordArr.push_back(gap);
    }
}