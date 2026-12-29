# Phase 698 — Native user stack and guard pages

Adds a native x86-64 user-stack owner for a process PML4 root. It allocates physical frames from PMM, invokes a platform zero-frame callback before mapping, and maps each stack page as user-writable and NX through the existing page-table API. It checks the lower and upper guard slots plus every stack page before allocating frames.

The usable interval is [stack_base, stack_top). One 4 KiB page below and one above remain unmapped. The stack top is page aligned and therefore 16-byte aligned for the initial ABI handoff; the caller still places the process-entry frame and arguments according to the System V AMD64 ABI.

Teardown removes mappings before freeing frames. Failed unmap/free retains per-page ownership for retry. Calls must be externally serialized with other mutations of the same address space. This manager does not set RSP, enter Ring 3, or configure TSS; those remain later integration work.

Validation: sh pengujian/os/uji_x86_64_native_user_stack_fase698.sh.
