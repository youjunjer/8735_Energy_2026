#ifndef __OBJECTCLASSLIST_H__
#define __OBJECTCLASSLIST_H__

struct ObjectDetectionItem {
    uint8_t index;
    const char* objectName;
    uint8_t filter;
};

ObjectDetectionItem itemList[6] = {
    {0, "Croissant", 1},
    {1, "bread", 1},
    {2, "hamburger", 1},
    {3, "round", 1},
    {4, "sandwich", 1},
    {5, "toast", 1}
};

#endif
