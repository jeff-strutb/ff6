# Field, objects and party: what has no native form of its own

Merged into another routine:

- C0:5742 ObjectMoveNext, C0:5746 ObjectMoveIfListed, C0:5748 ObjectMoveSkip, C0:5801 ObjectMoveLoopEnd: the loop of ObjectMoveAll (object_motion.c)
- C0:7656 ObjectHandleNext: the loop of ObjectMoveSome (object_moves.c)
- C0:7662 ObjectMoveRandom, C0:76DE ObjectMovePlayer: cases of ObjectHandleOne (object_moves.c)
- C0:7801 ObjectScriptNext, C0:7B9A ObjectScriptStep: the loop of ObjectMoveScript (object_script.c); the table of its commands is a `switch` there
- C0:5B34 SpriteBuildLoopEnd: the loop of SpriteBuildAll (object_sprites.c)
- C0:5938 SpriteOrderLeaderHalves: SpriteBuildPerson gives the leader's halves their places at once (object_sprites.c)

Hardware only:

- C0:56E3 SpriteMakeHighBitTables: masks for the packed ninth bits and sizes; a Sprite has its place and size whole
- C0:6721 ObjectSetNinthBitUpper: the same, for vehicles
- C0:674C ObjectSetNinthBitLower: the same
- C0:70B6 ObjectBuildOffsetTable: objects are found by their number in `objects`

Nothing reaches it:

- C0:711D ObjectPartyToThisMap
