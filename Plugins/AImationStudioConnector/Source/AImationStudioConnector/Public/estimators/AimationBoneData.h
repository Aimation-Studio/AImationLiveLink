

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class EAimationBone : uint8
{
    Nose UMETA(DisplayName = "Nose"), // 0
    LEye2 UMETA(DisplayName = "Left eye middle"),
    LEye3 UMETA(DisplayName = "Left eye inner"),
    LEye1 UMETA(DisplayName = "Left eye outer"),
    REye2 UMETA(DisplayName = "Right eye middle"),
    REye3 UMETA(DisplayName = "Right eye inner"),
    REye1 UMETA(DisplayName = "Right eye outer"),
    LEar UMETA(DisplayName = "Left ear"),
    REar UMETA(DisplayName = "Right ear"),
    LLip UMETA(DisplayName = "Left lip"),
    RLip UMETA(DisplayName = "Right lip"), // 10
    LShoulder UMETA(DisplayName = "Left shoulder"),
    RShoulder UMETA(DisplayName = "Right shoulder"),
    LElbow UMETA(DisplayName = "Left elbow"),
    RElbow UMETA(DisplayName = "Right elbow"),
    LWrist UMETA(DisplayName = "Left wrist"),
    RWrist UMETA(DisplayName = "Right wrist"),
    LHand1 UMETA(DisplayName = "Left hand Pinky"),
    RHand1 UMETA(DisplayName = "Right hand Pinky"),
    LHand2 UMETA(DisplayName = "Left hand Index"),
    RHand2 UMETA(DisplayName = "Right hand Index"), // 20
    LHand3 UMETA(DisplayName = "Left hand Thumb"),
    RHand3 UMETA(DisplayName = "Right hand Thumb"),
    LHip UMETA(DisplayName = "Left hip"),
    RHip UMETA(DisplayName = "Right hip"),
    LKnee UMETA(DisplayName = "Left knee"),
    RKnee UMETA(DisplayName = "Right knee"),
    LFoot1 UMETA(DisplayName = "Left foot ankle"),
    RFoot1 UMETA(DisplayName = "Right foot ankle"),
    LFoot2 UMETA(DisplayName = "Left foot heel"),
    RFoot2 UMETA(DisplayName = "Right foot heel"), // 30
    LFoot3 UMETA(DisplayName = "Left foot index toe"),
    RFoot3 UMETA(DisplayName = "Right foot index toe"),
    Midhip UMETA(DisplayName = "Midhip"),
    Neck UMETA(DisplayName = "Neck"),
    // Left hand advanced
    WRIST_L UMETA(DisplayName = "Left hand wrist"),
    THUMB_CMC_L UMETA(DisplayName = "Left hand thumb cmc"),
    THUMB_MCP_L UMETA(DisplayName = "Left hand thumb mcp"),
    THUMB_IP_L UMETA(DisplayName = "Left hand thumb dip"),
    THUMB_TIP_L UMETA(DisplayName = "Left hand thumb tip"),
    INDEX_FINGER_MCP_L UMETA(DisplayName = "Left hand index mcp"), // 40
    INDEX_FINGER_PIP_L UMETA(DisplayName = "Left hand index pip"),
    INDEX_FINGER_DIP_L UMETA(DisplayName = "Left hand index dip"),
    INDEX_FINGER_TIP_L UMETA(DisplayName = "Left hand index tip"),
    MIDDLE_FINGER_MCP_L UMETA(DisplayName = "Left hand middle mcp"),
    MIDDLE_FINGER_PIP_L UMETA(DisplayName = "Left hand middle pip"),
    MIDDLE_FINGER_DIP_L UMETA(DisplayName = "Left hand middle dip"),
    MIDDLE_FINGER_TIP_L UMETA(DisplayName = "Left hand middle tip"),
    RING_FINGER_MCP_L UMETA(DisplayName = "Left hand ring mcp"),
    RING_FINGER_PIP_L UMETA(DisplayName = "Left hand ring pip"),
    RING_FINGER_DIP_L UMETA(DisplayName = "Left hand ring dip"), // 50
    RING_FINGER_TIP_L UMETA(DisplayName = "Left hand ring tip"),
    PINKY_MCP_L UMETA(DisplayName = "Left hand pinky mcp"),
    PINKY_PIP_L UMETA(DisplayName = "Left hand pinky pip"),
    PINKY_DIP_L UMETA(DisplayName = "Left hand pinky dip"),
    PINKY_TIP_L UMETA(DisplayName = "Left hand pinky tip"),
    // Right hand advanced
    WRIST_R UMETA(DisplayName = "Right hand wrist"),
    THUMB_CMC_R UMETA(DisplayName = "Right hand thumb cmc"),
    THUMB_MCP_R UMETA(DisplayName = "Right hand thumb mcp"),
    THUMB_IP_R UMETA(DisplayName = "Right hand thumb dip"),
    THUMB_TIP_R UMETA(DisplayName = "Right hand thumb tip"),
    INDEX_FINGER_MCP_R UMETA(DisplayName = "Right hand index mcp"),
    INDEX_FINGER_PIP_R UMETA(DisplayName = "Right hand index pip"),
    INDEX_FINGER_DIP_R UMETA(DisplayName = "Right hand index dip"),
    INDEX_FINGER_TIP_R UMETA(DisplayName = "Right hand index tip"),
    MIDDLE_FINGER_MCP_R UMETA(DisplayName = "Right hand middle mcp"),
    MIDDLE_FINGER_PIP_R UMETA(DisplayName = "Right hand middle pip"),
    MIDDLE_FINGER_DIP_R UMETA(DisplayName = "Right hand middle dip"),
    MIDDLE_FINGER_TIP_R UMETA(DisplayName = "Right hand middle tip"),
    RING_FINGER_MCP_R UMETA(DisplayName = "Right hand ring mcp"),
    RING_FINGER_PIP_R UMETA(DisplayName = "Right hand ring pip"),
    RING_FINGER_DIP_R UMETA(DisplayName = "Right hand ring dip"),
    RING_FINGER_TIP_R UMETA(DisplayName = "Right hand ring tip"),
    PINKY_MCP_R UMETA(DisplayName = "Right hand pinky mcp"),
    PINKY_PIP_R UMETA(DisplayName = "Right hand pinky pip"),
    PINKY_DIP_R UMETA(DisplayName = "Right hand pinky dip"),
    PINKY_TIP_R UMETA(DisplayName = "Right hand pinky tip")
};
