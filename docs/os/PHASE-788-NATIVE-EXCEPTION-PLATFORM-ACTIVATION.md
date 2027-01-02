# Phase 788 — BSP Native Exception Platform Activation Coordinator

## Scope

Adds a one-shot BSP activation coordinator for the native x86-64 exception
path. It composes the existing GDT/TSS manager, exception IDT configurator,
exception bridge and ISR address table.

## Activation order

1. Validate the caller-owned GDT/TSS and IDT objects, handler table, explicit
   IST map and mapped kernel stack tops. Preflight the one-shot bridge and
   resolve an initialized BSP dispatcher before mutating descriptor state.
2. Populate TSS.RSP0 and only the IST slots selected by the exception map.
3. Configure exception vectors 0–31 in the not-yet-installed IDT.
4. Load the GDT and task register.
5. Publish the exception bridge.
6. Load the IDT last, so the bridge is published before exception delivery.

A failure after GDT/TR activation remains terminal for the boot attempt because
CPU descriptor state has changed. Bridge preflight prevents a missing or
already-published bridge and an invalid BSP dispatcher from being discovered
only after LGDT. BSP boot code must serialize preflight/publication and must
fail-stop on any post-LGDT error.

## Ownership and prerequisites

The platform supplies stable, pinned and mapped descriptor-table storage,
executable ISR addresses, writable kernel/IST stack mappings, a valid BSP
dispatcher through `resolve_current`, and a non-returning fatal callback.
This coordinator does not allocate those resources, discover CPUs, or activate
AP-local GDT/TSS/IDT instances. The installed GDT must preserve the selector
contract expected by the current bootstrap code.

## Validation

The Phase 788 host regression checks initialized-dispatcher bridge preflight,
invalid/repeated activation rejection,
TSS stack assignment, GDT/TR-before-IDT ordering and IDT descriptor arguments.
The native build requires the coordinator symbol and CI runs the regression.

## Remaining proof

A host test and successful ELF link do not prove hardware delivery. QEMU must
still demonstrate an actual exception reaching the bridge, and the boot path
must supply real mapped stack/table addresses and a valid per-CPU dispatcher.
