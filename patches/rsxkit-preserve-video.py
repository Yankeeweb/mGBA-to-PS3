"""Patch pinned RSXKit to retain the active video mode at initialization."""
from pathlib import Path
p = Path("rsxkit/src/video.c")
s = p.read_text()
old = """static int init_video(const rsxkit_config *cfg)
{
	videoResolution res;
	int32_t id = pick_mode(cfg, &res);
	return id < 0 ? RSXKIT_EVIDEO : set_mode(id, &res);
}"""
new = """static int init_video(const rsxkit_config *cfg)
{
	(void)cfg;
	videoState st;
	videoResolution res;
	if (videoGetState(VIDEO_PRIMARY, 0, &st) != 0 ||
	    st.state != 0 ||
	    videoGetResolution(st.displayMode.resolution, &res) != 0 ||
	    !res.width || !res.height)
		return RSXKIT_EVIDEO;
	int32_t id = st.displayMode.resolution;
	int wide = id == VIDEO_RESOLUTION_720 || id == VIDEO_RESOLUTION_1080;
	if (st.displayMode.aspect != VIDEO_ASPECT_AUTO)
		wide = st.displayMode.aspect == VIDEO_ASPECT_16_9;
	rsxkit_g.screen.width = res.width;
	rsxkit_g.screen.height = res.height;
	rsxkit_g.screen.aspect = wide ? 16.0f / 9.0f : 4.0f / 3.0f;
	rsxkit_g.mode_id = id;
	return RSXKIT_OK;
}"""
if s.count(old) != 1:
    raise SystemExit("Unexpected RSXKit init_video source")
p.write_text(s.replace(old, new, 1))
print("RSXKit initialization preserves the validated active video state (raw state 0); reconfigure unchanged")
