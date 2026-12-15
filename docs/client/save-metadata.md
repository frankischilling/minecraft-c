# Save metadata

The world selection list reads `level.dat`, then `level.dat_old` when the
primary file is absent or its caught read error has been reported. It uses the
existing incremental File, GZIP, NBT and WorldInfo owners. Reading the list does
not open a WorldStore, create `session.lock`, rename files or change save data.

`mc_client_save_formats_bind_diagnostics` binds one synchronous callback to a
SaveFormat namespace. The callback receives the exact folder name, a flag for
the backup file, and the complete caught error with its File, GZIP, NBT or
WorldInfo cause. All arguments are borrowed until the callback returns. Its
owner must outlive the namespace, and the callback must not reenter that
namespace.

Return `true` after reporting the error. The reader then retires the rejected
candidate's decode owners and any failed WorldInfo object before continuing.
A primary error leads to the backup lookup. Listing skips a world if no
readable candidate remains. Direct metadata reads and conversion queries
return `MC_CLIENT_SAVE_INFO_ERROR` in that case, with the caught cause intact.
They do not report the folder as vacant. World creation uses a null Info
result to choose an unused folder, so returning null for rejected metadata
could otherwise permit existing save data to be overwritten. A failed cleanup
stops the operation and preserves the remaining owners for explicit cleanup.

Return `false` to keep the caught error and retained candidate available for
inspection. A namespace without a callback also stops at that diagnostic
dependency. Allocation failures, native resource limits, unsupported providers
and ownership errors always stop the read. The callback cannot turn those
failures into a missing world.

The authored SaveFormat tests cover malformed GZIP headers, truncated NBT,
failed WorldInfo construction, a valid backup, an unreadable metadata
directory, an unreadable backup, a declined callback and an exhausted native
allocation budget. The close-fault variant also checks that cleanup errors
stop fallback and that cleanup does not close the same descriptor twice.
The existing unbound tests continue to inspect the retained failure prefixes.
Direct-read and conversion controls reject a corrupt primary with no backup,
a missing primary with a corrupt backup, and a corrupt pair. Listing skips
those directories and continues with readable worlds.

These callbacks belong to SaveFormat's metadata reads and world listing. The
separate WorldStore load path keeps its own diagnostic dependencies. A save
appearing in the list does not establish that its WorldStore can load through
every error condition.

Build `mc_test_save_format` and `mc_test_save_format_close`, then run the
`client.save_format` CTests for the available toolchain.

The client prints one diagnostic per rejected file. To exercise both menu
visits, add `--check-save-recovery` to the [Iron Door run](../performance/saved-world-frames.md#iron-door-reload).
The fixture damages a primary file in one neighboring save and both files
in another. The client reports all three files on each visit, reads the
first backup and skips the unreadable save. The selected world still saves
and reloads. The fixture checks that both neighboring saves are unchanged.
