# iokitd: IOSurfaceRoot stays findable while a client has it open

Build iosurfaceroot-shared-client.c against IOKit and CoreFoundation, run it in the guest and on macOS.

Installed baseline: after the first IOServiceOpen the second lookup of IOSurfaceRoot returns 0 or stalls for seconds (iokitd dropped the service's own send right, and later restarts). Candidate: PASS.
