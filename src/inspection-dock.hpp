#pragma once
#include <obs-frontend-api.h>
class FrameCapture;
void inspection_dock_register(FrameCapture *capture);
void inspection_dock_event(obs_frontend_event event);
void inspection_dock_unregister();
