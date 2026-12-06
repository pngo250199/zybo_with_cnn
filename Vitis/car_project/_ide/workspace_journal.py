# 2026-11-22T15:53:02.727667660
import vitis

client = vitis.create_client()
client.set_workspace(path="car_project")

platform = client.get_component(name="hw_pcam")
status = platform.update_hw(hw_design = "$COMPONENT_LOCATION/hw/system_wrapper.xsa")

status = platform.build()

platform = client.get_component(name="linux_platform")
status = platform.update_hw(hw_design = "$COMPONENT_LOCATION/../../../../Downloads/Pcam/Zybo-Z7-10-Pcam-5C-hw.xpr/hw/system_wrapper.xsa")

status = platform.build()

comp = client.get_component(name="cam_ref")
status = comp.update_platform(platform="$COMPONENT_LOCATION/../linux_platform/export/linux_platform/linux_platform.xpfm")

comp.build()

comp = client.get_component(name="pcam_hdmi")
comp.build()

vitis.dispose()

