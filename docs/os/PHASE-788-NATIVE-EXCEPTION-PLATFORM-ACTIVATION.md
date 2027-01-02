# Phase 788 — BSP Native Exception Platform Activation Coordinator

## Scope

Adds a one-shot BSP activation coordinator for the native x86-64 exception
path. It composes the existing GDT/TSS manager, exception IDT configurator,
exception bridge and ISR address table.

## Activation order

1. Validate the caller-owned GDT/TSS and IDT objects, bridge callbacks,
   handler table, explicit IST map and mapped kernel stack tops.
2. Populate TSS.RSP0 and only the IST slots selected by the exception map.
3. Configure exception vectors 0–31 in the not-yet-installed IDT.
4. Load the GDT and task register.
5. Publish the exception bridge.
6. Load the IDT last, so the bridge is published before exception delivery.

A failure after bridge publication is terminal for the boot attempt because
the bridge is intentionally one-shot. The caller must fail-stop rather than
attempt a second activation with a different callback object.

## Ownership and prerequisites

The platform supplies stable, pinned and mapped descriptor-table storage,
executable ISR addresses, writable kernel/IST stack mappings, a valid BSP
dispatcher through `resolve_current`, and a non-returning fatal callback.
This coordinator does not allocate those resources, discover CPUs, or activate
AP-local GDT/TSS/IDT instances. The installed GDT must preserve the selector
contract expected by the current bootstrap code.

## Validation

The Phase 788 host regression checks invalid/repeated activation rejection,
TSS stack assignment, GDT/TR-before-IDT ordering and IDT descriptor arguments.
The native build requires the coordinator symbol and CI runs the regression.

## Remaining proof

A host test and successful ELF link do not prove hardware delivery. QEMU must
still demonstrate an actual exception reaching the bridge, and the boot path
must supply real mapped stack/table addresses and a valid per-CPU dispatcher.
