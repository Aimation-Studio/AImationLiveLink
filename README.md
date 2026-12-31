# AImation Studio Connector for Unreal Engine 5.9

Play a take in AImation Studio and preview the same pose on a character in Unreal Editor. Scrub or loop the Studio timeline to check a foot placement without exporting the animation again.

![The Studio mannequin and an Unreal character lifting the same knee through Live Link](Docs/LiveLink.gif)

The preview pairs frame-matched recordings of Studio and a running Unreal scene. The Unreal actor used Live Link with no animation clip assigned.

## Compatibility

| Component | Tested configuration |
| --- | --- |
| Connector | 2.0.0 beta, editor module |
| Unreal | 5.9.0, Win64, build 61469031 |
| AImation Studio | 0.9.50 on the same PC |
| Source rig | Default Studio mannequin, 65 bones including hands |
| Live Link subject | `AImation`, Animation role |

This source reads the current 3D pose from an open take. Camera capture and estimation happen in Studio. The connector does not estimate motion from a live phone feed. The editor module is unavailable in standalone packaged games.

## Install and preview a take

1. Close Unreal Editor and extract the Core archive into the project's `Plugins` folder. Check for `Plugins/AImationStudioConnector/AImationStudioConnector.uplugin`. Keep any older installation backed up outside the project.
2. Open **Edit → Plugins** in Unreal. Enable **Live Link** and **AImation Studio Connector**, then restart the editor if prompted.
3. In Studio, choose **File → Load Sample Scene**. Select the motion track and keep the default mannequin. Enable the local server under **File → Settings → MCP / Automation**. Read the actual port from the Studio status bar. The default is `47615`.
4. Open the **Live Link** panel from the Unreal **Window** menu. Choose **+ Add → AImation Studio**, enter the Studio port and click **Connect**. Look for a green check and the Animation subject `AImation`.
5. In the Animation Blueprint for a matching mesh, connect a **Live Link Pose** node to **Output Pose** and set **Subject Name** to `AImation`. Assign the blueprint to the mesh and start **Simulate** or **Play in Editor**.
6. Play the Studio take, pause it and scrub backwards. The character should follow the playhead. An idle editor viewport can stay in the reference pose.

Core contains the connector and its source. Supply your own matching character. A different target skeleton needs retargeting in Unreal. The source rig in Studio must still match the supported mannequin. See [Epic's Live Link documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/live-link-in-unreal-engine).

## Connection and diagnostics

The connector makes asynchronous, read-only `GET /pose/frame` requests to `127.0.0.1` on the selected port. It uses Latest evaluation and allows up to 60 requests per second with three in flight. Playback rate depends on Studio, the editor tick rate and response time. Polling can skip frames. Use FBX for a complete offline export.

- If no subject appears, check the MCP indicator, port and active take. Keep Studio open. The connector retries automatically.
- If the pose is invalid, check the source rig. The decoder strips FBX namespaces and matches all 65 names. Missing, duplicate or unrecognized bones invalidate the sample.
- If the mesh stays still, check the animation class and start simulation. Keep one active source named `AImation`.
- **Legacy WebSocket** retains the binary protocol for older installations. Select **AImation Studio** for 0.9.50. The legacy protocol and its sample assets were outside the playback test.

Editor Python users can call `unreal.AimationStudioLiveLinkLibrary.connect(47615)` to create a source. Save the returned GUID. Call `get_pose()` on a later editor tick and `disconnect(guid)` when finished. Frame `-1` means no pose is available. Transforms are parent-local in centimeters. Live Link string metadata includes the original frame index under `StudioFrame`.

## Build and verify

Use PowerShell 7 and an Unreal 5.9 C++ toolchain on Windows. From the repository root, run the following command with a short, writable output path.

```powershell
.\Scripts\Package-Connector.ps1 -Engine 'C:\Program Files\Epic Games\UE_5.9\Engine' -Output 'D:\Builds\AImation'
```

The script calls Unreal Automation Tool with strict includes, checks the editor binary and creates a Core ZIP. Add `-IncludeLegacyContent` for the larger archive with the original content directory. An existing ZIP is never overwritten.

Build `AImationUEPluginProjEditor` in Development Win64 and run `Automation RunTests AImation.LiveLink` in the Unreal console. The tests cover coordinate conversion, reversed bone order, invalid samples, preset validation and source shutdown.

For an end-to-end check, run the sample take in a project with a matching mesh and no animation sequence assigned. Verify a paused pose, continuous playback, a backwards seek, removal and reconnection. During verification on UE 5.9.0 the Core package received 89 distinct frames in 3.006 seconds from a 30 fps take. Seven requested poses matched, including two after reconnecting. Across five reference frames, maximum joint position deviation from the independent FBX import was below 0.1 mm.
