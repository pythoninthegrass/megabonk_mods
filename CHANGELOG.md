# Changelog

## [0.3.0](https://github.com/pythoninthegrass/megabonk_mods/compare/v0.2.0...v0.3.0) (2026-12-17)


### Features

* bridge native and lifted arm64 calls with typed adapters ([489e95a](https://github.com/pythoninthegrass/megabonk_mods/commit/489e95acd94cd50a14ee52e4530b4aa5ae930781))
* **conker:** add the Conker Colors extraction and pack pipeline ([f817a0b](https://github.com/pythoninthegrass/megabonk_mods/commit/f817a0be3d9efb8c11ecb4ca42e4a9757ab57501))
* **harness:** add gold command to read or set the player's gold ([ba891b7](https://github.com/pythoninthegrass/megabonk_mods/commit/ba891b7afe3c262a634dda1260b4d4e9f50d1480))
* **harness:** add press-button command pressing a stock UI button by name ([89ca613](https://github.com/pythoninthegrass/megabonk_mods/commit/89ca61364d544c1bc89717344777ccd71f126c91))
* **harness:** add silver command to read or set the profile's silver ([7bc0186](https://github.com/pythoninthegrass/megabonk_mods/commit/7bc018666767fd17630c84e75ccf9fa8122cf74c))
* **harness:** add ui-buttons command listing the game's own UI buttons ([8e1f815](https://github.com/pythoninthegrass/megabonk_mods/commit/8e1f815b18553bdf00ae56c41a02daffb04be852))
* **harness:** expose run gold through the CLI, MCP and console ([9dd68d9](https://github.com/pythoninthegrass/megabonk_mods/commit/9dd68d993f4af5aedba9448f874c32a82f769d94))
* **harness:** report the stock screen and open window in state ([ba6b031](https://github.com/pythoninthegrass/megabonk_mods/commit/ba6b0318179a53bab62723afeacd34df7d7a1a9c))
* **harness:** wire the silver command into run.py, MCP and the console ([d211b93](https://github.com/pythoninthegrass/megabonk_mods/commit/d211b935ad5dcbd24958f87cefe6c6b6136f2218))
* **il2cpp_dump:** dump the pinned Linux pair and score its names ([f57d6a3](https://github.com/pythoninthegrass/megabonk_mods/commit/f57d6a340de77a12e0673a579086eeb812ebeca4))
* **kf1:** add Mountain Pass brush geometry to rendering and collision ([acbd6e5](https://github.com/pythoninthegrass/megabonk_mods/commit/acbd6e59a0523efd96c835b42e0430fd3b642937))
* **kf1:** add ordered CSG compile of the Mountain Pass brushes ([ba225df](https://github.com/pythoninthegrass/megabonk_mods/commit/ba225df37c39f8b1fb121d7a3795efffe571bd7f))
* **kf1:** build the Mountain Pass pack from a committed Unity builder ([81c4ef2](https://github.com/pythoninthegrass/megabonk_mods/commit/81c4ef2d867ce7954d14e449414154da7defc9b4))
* **kf1:** capture oracle poses with a UE2 mutator ([dc7915c](https://github.com/pythoninthegrass/megabonk_mods/commit/dc7915c602ac92e86cccc950b8957b80d4f8d5d9))
* **kf1:** compare the Mountain Pass port and the original by matched rays ([efd802f](https://github.com/pythoninthegrass/megabonk_mods/commit/efd802f1b6501f0bda5b5c04bb426d96381a966b))
* **kf1:** compute terrain layer weights and per-layer UVs ([2c45da2](https://github.com/pythoninthegrass/megabonk_mods/commit/2c45da20bfeba772381d905dc472fab45ca638ff))
* **kf1:** derive the Mountain Pass preview level in the converter ([a711029](https://github.com/pythoninthegrass/megabonk_mods/commit/a7110292d384b946ca665784d6a9335655a8b587))
* **kf1:** draw the Mountain Pass sky dome camera-relative ([1142c42](https://github.com/pythoninthegrass/megabonk_mods/commit/1142c428446fc62ab55d369779c08f11712f1652))
* **kf1:** draw the Mountain Pass terrain from its painted layers ([437eba4](https://github.com/pythoninthegrass/megabonk_mods/commit/437eba46142523790cde81790d9b95c6757ca6cf))
* **kf1:** enlarge cars and trucks 20 percent ([3c40b2f](https://github.com/pythoninthegrass/megabonk_mods/commit/3c40b2ff4e06f5642b6436e117c55fb599e5824c))
* **kf1:** enlarge the bus, ambulance and camper trailer with the other vehicles ([574f966](https://github.com/pythoninthegrass/megabonk_mods/commit/574f966240e31024d2f02d4ea7cc65f2600e3677))
* **kf1:** fold the pack entry and bundle placement into the generated level ([a945442](https://github.com/pythoninthegrass/megabonk_mods/commit/a945442b8282e783df4f15e41c6d4b21341a8653))
* **kf1:** generate Mountain Pass shrines, chests and vendors at base-game density ([f966518](https://github.com/pythoninthegrass/megabonk_mods/commit/f96651803c6f81d65676252d9ac8fd6b26eae27e))
* **kf1:** inventory the Mountain Pass terrain layers and recover their textures ([ac8e0b7](https://github.com/pythoninthegrass/megabonk_mods/commit/ac8e0b7f83eb7103d0b34d5b990734df4503b013))
* **kf1:** light Mountain Pass from the zone settings in its T3D ([5e01283](https://github.com/pythoninthegrass/megabonk_mods/commit/5e012833ee2ccac28396383cfece26732bdafb2b))
* **kf1:** measure the level's tone against the KF2 walkthrough ([55df0cf](https://github.com/pythoninthegrass/megabonk_mods/commit/55df0cf8f35cb5a6c851fcd9d21515a5ad5a6ae5))
* **kf1:** preserve authored ambient glow in pack materials ([07a8330](https://github.com/pythoninthegrass/megabonk_mods/commit/07a8330fc0a55bc2ee407ae87a8cc165bb8e192e))
* **kf1:** re-roll Mountain Pass shrine and power-up placement each run ([2a623ed](https://github.com/pythoninthegrass/megabonk_mods/commit/2a623ed4c3fb871a386bc1b7c0b34c1c3a175001))
* **kf1:** return Mountain Pass pit falls inland of the lip ([53191bb](https://github.com/pythoninthegrass/megabonk_mods/commit/53191bb03cfd283e862e9a2505f039193b8ef390))
* **kf1:** scatter the Mountain Pass decoration layers ([a1d37d5](https://github.com/pythoninthegrass/megabonk_mods/commit/a1d37d54cc761f849bfa3dd460347a5a22f0e2b3))
* **kf1:** warm the sky dome toward the sun's bearing ([58dc8a3](https://github.com/pythoninthegrass/megabonk_mods/commit/58dc8a38b2eb1e769b95b8cb7a305f77b57577d9))
* **levels:** add Conker Colors placement, pit recovery and miniboss grounding settings ([b88d90d](https://github.com/pythoninthegrass/megabonk_mods/commit/b88d90d22b3472a6698967b9283a178f4014990c))
* **lift:** accept a copied table base in the jump-table pointer chain ([0ace7ab](https://github.com/pythoninthegrass/megabonk_mods/commit/0ace7abb5b665f32e5819d85001e5518d90015e2))
* **lift:** account for every exception-bearing body and document the unwind contract ([87ee833](https://github.com/pythoninthegrass/megabonk_mods/commit/87ee8331b80a647458272db93ea79b5822f8b7e0))
* **lift:** account for every executable byte of the image before a full lift ([4077c2f](https://github.com/pythoninthegrass/megabonk_mods/commit/4077c2f14333e20b69b0aab973bd3470eccfae95))
* **lift:** account for every relocation and protect read-only data in the rebuilt image ([ef9c3a0](https://github.com/pythoninthegrass/megabonk_mods/commit/ef9c3a0dc0db5f0a04a3a7e7bf3439672f482dd7))
* **lift:** add raw register-file imports, a pending-exception guard and the guest unwinder runtime ([9ddafe0](https://github.com/pythoninthegrass/megabonk_mods/commit/9ddafe037a9a723679915ab597209bb3d14aba51))
* **lift:** audit frame bounds in targeted jump recovery ([32d933f](https://github.com/pythoninthegrass/megabonk_mods/commit/32d933f38a2f31905f3e59da83401d4bfa32649d))
* **lift:** bind cpuid and rdrand to host helpers in the generated shim ([d0fc767](https://github.com/pythoninthegrass/megabonk_mods/commit/d0fc7675bac5659df753dfd3cf1ebf368cb8ea84))
* **lift:** bound targeted jump-table recovery ([322e019](https://github.com/pythoninthegrass/megabonk_mods/commit/322e01990a0e7116cf16d3ce9b90ed232c0b96dc))
* **lift:** build unwind tables from frame descriptions and reject unrepresentable sets ([a204630](https://github.com/pythoninthegrass/megabonk_mods/commit/a204630975436efef0cd297800eec38bd31c6f9a))
* **lift:** check landing pads of every LSDA body against dumped pcode ([3f89de4](https://github.com/pythoninthegrass/megabonk_mods/commit/3f89de41d498fef0d8445573d6d4ed0d4234f766))
* **lift:** decide switch cases from the image's table bytes ([0ebce80](https://github.com/pythoninthegrass/megabonk_mods/commit/0ebce802e8af9033e665cbb6dc45a13631ff2b96))
* **lift:** define every PLT stub as an alias, an SDK-cleared host call or a named abort ([439d7e1](https://github.com/pythoninthegrass/megabonk_mods/commit/439d7e12b9d7cb033247d26b4d4c39b390dd2cde))
* **lift:** emit pending-unwind checks and landing-pad dispatch behind an unwind mode ([a7092cf](https://github.com/pythoninthegrass/megabonk_mods/commit/a7092cf92a80e7a25c8bb8f1689574b01a7a111b))
* **lift:** execute a lifted shipped method natively on arm64 ([763d2f1](https://github.com/pythoninthegrass/megabonk_mods/commit/763d2f1ca08855e515a5b2c559ce4864db8dfe56))
* **lift:** export typed il2cpp API functions from the linked arm64 image ([bc1e629](https://github.com/pythoninthegrass/megabonk_mods/commit/bc1e62997a071a6971e8f7e8c644da996bae8515))
* **lift:** give each export call a private guest TLS block ([7458432](https://github.com/pythoninthegrass/megabonk_mods/commit/745843225389d9f70c1e2cce4b6660ef88bc4b8a))
* **lift:** implement pshuflw immediate word shuffle ([2cf00be](https://github.com/pythoninthegrass/megabonk_mods/commit/2cf00be809451e65085a567df3600bc1f2c064c5))
* **lift:** lift a handed-over indirect jump as a sibling call ([a1131ee](https://github.com/pythoninthegrass/megabonk_mods/commit/a1131eea145a93f4ab2da3db3845aa645641bfe9))
* **lift:** link the lifted image into one arm64 dylib ([30f0bab](https://github.com/pythoninthegrass/megabonk_mods/commit/30f0bab247905a07b6e6c1aa5ef69deb56f6aba2))
* **lift:** lower a BRANCHIND on a fixed memory word as a tail call at a proven frame ([d66dfcf](https://github.com/pythoninthegrass/megabonk_mods/commit/d66dfcf021c2ba5b751edf57989b71b7769c5bd5))
* **lift:** lower a lazily resolved icall stub as a tail call ([6ab5ce9](https://github.com/pythoninthegrass/megabonk_mods/commit/6ab5ce9252193c16dcf1da36f776ba32936a03fe))
* **lift:** lower a proven-balanced BRANCHIND as an indirect tail call ([2e08d77](https://github.com/pythoninthegrass/megabonk_mods/commit/2e08d77467e29d226be1700a5c63bc7e68f328b1))
* **lift:** lower a switch from the image's own jump-table bytes ([04145b7](https://github.com/pythoninthegrass/megabonk_mods/commit/04145b7a4c654548fe6df9884d2da6a486813ac0))
* **lift:** lower Ghidra lock regions as arm64 atomics ([43e31fa](https://github.com/pythoninthegrass/megabonk_mods/commit/43e31fa0120b69dff6ce8fac166b7cc074d79371))
* **lift:** lower maxpd, packssdw, movmskpd and pshufhw ([b2570f5](https://github.com/pythoninthegrass/megabonk_mods/commit/b2570f5adf44dd979ae634a81b633ad97f1e3fc7))
* **lift:** lower packed float sign-bit masks ([03ec21b](https://github.com/pythoninthegrass/megabonk_mods/commit/03ec21be706d08370f99306f09d5f6fa863fb7d1))
* **lift:** lower the 80-bit x87 float ops the image contains ([efbf4bc](https://github.com/pythoninthegrass/megabonk_mods/commit/efbf4bc41de34062e46d50d9fd1b596e4d70c8cd))
* **lift:** lower the CALLOTHER tail of the pinned image ([578a9a2](https://github.com/pythoninthegrass/megabonk_mods/commit/578a9a2d912cbb1d4a731b44d663c5cbe6ffa6a9))
* **lift:** match typed catch through relocated typeinfo words ([eff8e35](https://github.com/pythoninthegrass/megabonk_mods/commit/eff8e359f65ce2ae0a78d3e4ae6417d66a96cd45))
* **lift:** name scored bodies from the Linux metadata dump ([2b3f60f](https://github.com/pythoninthegrass/megabonk_mods/commit/2b3f60fda365ef02115ceb69ac5735bb3e4d3c1b))
* **lift:** parse call-frame rows and landing pads from exception metadata ([8773b5c](https://github.com/pythoninthegrass/megabonk_mods/commit/8773b5c16b39329cc11b50ad0cc45c70a05ccbc7))
* **lift:** prove a switch's bound on every path to its indexed load ([ba6ee9e](https://github.com/pythoninthegrass/megabonk_mods/commit/ba6ee9ea3485501750be2ad4f66f6d65ed9cafc5))
* **lift:** provide locale, file, thread, semaphore and signal-set services reached by il2cpp_init ([601ea23](https://github.com/pythoninthegrass/megabonk_mods/commit/601ea236204a93e2e175665deb3c11b01f2fb3a6))
* **lift:** provide macOS platform services for the lifted image's startup path ([828c543](https://github.com/pythoninthegrass/megabonk_mods/commit/828c543fb5cf709b809e5921f8dec0b445a06271))
* **lift:** read a table base copied aside or set once in the body ([5b02e8e](https://github.com/pythoninthegrass/megabonk_mods/commit/5b02e8e36b5220fda225807b352cf73f4defaf0e))
* **lift:** read the bound checks around a switch from the listing ([44bfeaf](https://github.com/pythoninthegrass/megabonk_mods/commit/44bfeaf9fb13db3153100080826245741e7d6009))
* **lift:** reject typed catch and exception specifications in unwind tables ([0e0716c](https://github.com/pythoninthegrass/megabonk_mods/commit/0e0716ccc2846b01749e18d9a614d6a649148c7b))
* **lift:** report evidence switches in the blocker rescore summary ([90cb28f](https://github.com/pythoninthegrass/megabonk_mods/commit/90cb28f96a6e8272543e26d5eabb13b703bf960e))
* **lift:** resume rescoring baseline blockers ([ebd9ca8](https://github.com/pythoninthegrass/megabonk_mods/commit/ebd9ca89b0091d37f91748afc4642dc20fa68cdb))
* **lift:** run the ELF startup hooks when the rebuilt image loads ([f9fce09](https://github.com/pythoninthegrass/megabonk_mods/commit/f9fce098357b4e528718ad6591a6e13add93075a))
* **lift:** run the shipped libsupc++ lifted under the guest unwinder ([15b3911](https://github.com/pythoninthegrass/megabonk_mods/commit/15b39115af8e0d450946cb7e94cab52769d57ca1))
* **lift:** score the pinned executable image in resumable shards ([cf2ed81](https://github.com/pythoninthegrass/megabonk_mods/commit/cf2ed81ade962e4e6547b134c06a1ba0a8c16932))
* **lift:** trap unresolved jumps and plan whole-image relocations ([8ff8ea2](https://github.com/pythoninthegrass/megabonk_mods/commit/8ff8ea2db7808fee6747dd8b26d5b8aa0120795b))
* **lift:** unwind lifted C++ exceptions through a guest-stack unwinder ([7f86a3d](https://github.com/pythoninthegrass/megabonk_mods/commit/7f86a3d150828969c2e4c8fbe187fe5189ead7b2))
* **mod:** allow the fox dev character for scale comparison ([fec2ee5](https://github.com/pythoninthegrass/megabonk_mods/commit/fec2ee5e4a3d21bdb96e41809cb13cd4bd0632be))
* **mod:** say which steam_api64 backs a readiness verdict ([25eebe8](https://github.com/pythoninthegrass/megabonk_mods/commit/25eebe853c2f70632940678c3b97e1f515581bdf))
* **re:** add arm64 liftability probe for the shipped il2cpp code ([d7628ee](https://github.com/pythoninthegrass/megabonk_mods/commit/d7628eeded6373df8543ffdaa11025bcb3428f94))
* **re:** audit the indirect tail-call rule against the decompiler ([6407cd2](https://github.com/pythoninthegrass/megabonk_mods/commit/6407cd2ad33b7949f20b95af465d8058c10b018d))
* **re:** census base-relative relocations by what they point at ([a4efd98](https://github.com/pythoninthegrass/megabonk_mods/commit/a4efd98ee67d5d41952735a4bd6e5ce88a11178d))
* **re:** census exception handling across the il2cpp section ([5426506](https://github.com/pythoninthegrass/megabonk_mods/commit/5426506c044e11e24e810f2930da25fed03853cf))
* **re:** census hole kinds on larger samples and account for dropped bodies ([c31c918](https://github.com/pythoninthegrass/megabonk_mods/commit/c31c918c00e28e72ce9fd3af7169a353b27b06d9))
* **re:** classify the unresolved computed jumps left in the lift sample ([c226525](https://github.com/pythoninthegrass/megabonk_mods/commit/c226525569a322473313e1d097ba20418aa16831))
* **re:** compare LLVM optimisation pipelines on lifted code ([276074d](https://github.com/pythoninthegrass/megabonk_mods/commit/276074d7cac642f82c74acc7a11762fe1b8c53ac))
* **re:** find which blocked lift bodies the Linux game executes ([1b13032](https://github.com/pythoninthegrass/megabonk_mods/commit/1b13032f32d7e61689db25fc5d75888267c9b011))
* **re:** lift packed float and double division in the pcode emitter ([e2ce897](https://github.com/pythoninthegrass/megabonk_mods/commit/e2ce897cf15f274a14131257de6c4f7d202880e0))
* **re:** lift packed float minps and maxps with the x86 lane rule ([47ca036](https://github.com/pythoninthegrass/megabonk_mods/commit/47ca0366f4fdcc6fbbb03b35b8a1cbf5fb1e911c))
* **re:** match x86 float-to-int conversion in the pcode emitter ([1425908](https://github.com/pythoninthegrass/megabonk_mods/commit/1425908ab68cc26f4df6b018c471326504de1c9d))
* **research:** bind the Il2Cpp runtime by symbol without a mod loader ([a827655](https://github.com/pythoninthegrass/megabonk_mods/commit/a82765561e519b743c04807282b74b095db4486c))
* **research:** record the exception a shipped method throws as an oracle ([d5f4624](https://github.com/pythoninthegrass/megabonk_mods/commit/d5f4624e049baec788790c06c5cc40ce932d4463))
* **research:** score the ELF-load-and-shim step behind Route B ([829ca64](https://github.com/pythoninthegrass/megabonk_mods/commit/829ca640a21c18979299411cefed078cb2716a57))
* **runtime:** add a bounded shipped IL2CPP gate ([9159c26](https://github.com/pythoninthegrass/megabonk_mods/commit/9159c265a555b0789d9930b7720c231362969821))
* **scripts:** add an Unreal Engine 3 package header reader ([f3846b7](https://github.com/pythoninthegrass/megabonk_mods/commit/f3846b753d2ec9322bfe10c78aa5fced5e83181e))
* **scripts:** convert the Killing Floor 1 Mountain Pass export ([387ce38](https://github.com/pythoninthegrass/megabonk_mods/commit/387ce38271d3765435e835017aba88770d074e9a))
* **vita:** add a script that renders the Lil Bark and Fox sprites ([3d91344](https://github.com/pythoninthegrass/megabonk_mods/commit/3d91344f9978d859b6a1574cb420febc189b6e8b))
* **vita:** add boss, final swarm and portal exit to the combat slice ([b8190bf](https://github.com/pythoninthegrass/megabonk_mods/commit/b8190bf0eee1e4ca3e1b74f363204cdd786d3527))
* **vita:** add CL4NK with the Revolver, silver and quest purchases ([15c5ce2](https://github.com/pythoninthegrass/megabonk_mods/commit/15c5ce2abea2d6b6e6e4807fc428191777d76142))
* **vita:** add debug-only command queue with state reply ([5079c75](https://github.com/pythoninthegrass/megabonk_mods/commit/5079c752197c673dabef68f91bf0b9f31e1e767e))
* **vita:** add Forest combat feasibility prototype ([aa3d6db](https://github.com/pythoninthegrass/megabonk_mods/commit/aa3d6db33c9d03b0c1d7fd5f9c7825e05cf179c3))
* **vita:** add Fox with the Firestaff as a second offline starter ([eccfa11](https://github.com/pythoninthegrass/megabonk_mods/commit/eccfa115c772bf1792ad410dc7cc0e30710f535c))
* **vita:** add gameplay commands to the debug harness ([e7b3928](https://github.com/pythoninthegrass/megabonk_mods/commit/e7b3928363c3c96c4575c1274be917adf581ed50))
* **vita:** add map-aware unlock gates and a Desert slice to the offline preview ([8192c17](https://github.com/pythoninthegrass/megabonk_mods/commit/8192c1735a4e2953ada236cc08abce5c7f8edae9))
* **vita:** add native hardware smoke test ([7fa66a9](https://github.com/pythoninthegrass/megabonk_mods/commit/7fa66a923027cf626815b6380e359a0893b117c9))
* **vita:** add offline starter preview and validate the content catalog ([8600363](https://github.com/pythoninthegrass/megabonk_mods/commit/86003630f6b6ca5cbdc0aa340de813ee3b340351))
* **vita:** add paired benchmark sweep and gate check to combat spike ([a01f355](https://github.com/pythoninthegrass/megabonk_mods/commit/a01f355ceacaa59e92918058aa027487fcb4b635))
* **vita:** add the Tier 3 final-boss portal, arena and clear record ([d3c37a8](https://github.com/pythoninthegrass/megabonk_mods/commit/d3c37a8425a45837a1f58e40190f88bb18e8481b))
* **vita:** add Tony McZoom character data and apply his move speed ([f448e1f](https://github.com/pythoninthegrass/megabonk_mods/commit/f448e1fcce71ea88ed4ee412d015c22a6a75d9b8))
* **vita:** aim offline preview weapons at the nearest enemy ([39421c6](https://github.com/pythoninthegrass/megabonk_mods/commit/39421c6c92583c2376530741d8d9f76609496433))
* **vita:** break down combat frame timing ([4f8ad5c](https://github.com/pythoninthegrass/megabonk_mods/commit/4f8ad5c3105f2cbcaa7fea83474f794dfd6b7112))
* **vita:** build a playable Forest graybox run ([518dd2a](https://github.com/pythoninthegrass/megabonk_mods/commit/518dd2a0ef0ef6f587a4a1579d614ae01105de5f))
* **vita:** choose Desert on the character screen and save its clears ([0cc7dc1](https://github.com/pythoninthegrass/megabonk_mods/commit/0cc7dc15ff8f08e2467315f0f0b51307304341ad))
* **vita:** decode user PNGs and draw the player sprite as a textured billboard ([09771aa](https://github.com/pythoninthegrass/megabonk_mods/commit/09771aae97e92b23ad1871373ee424c045396c4a))
* **vita:** fail VPK builds that contain the harness and document it ([af470de](https://github.com/pythoninthegrass/megabonk_mods/commit/af470de3941ae089461b9e09124de5bbd0db1d05))
* **vita:** freeze the user-supplied asset manifest from the reference art ([a209618](https://github.com/pythoninthegrass/megabonk_mods/commit/a2096186251458222f05fda54a25c40735c97bf1))
* **vita:** jump with Cross in the offline preview ([a662067](https://github.com/pythoninthegrass/megabonk_mods/commit/a6620674ff0a2042a1e6964b3de5e50327e31474))
* **vita:** load the user asset directory from ux0:data with a graybox fallback ([03d4056](https://github.com/pythoninthegrass/megabonk_mods/commit/03d405618f8956ef7bf1061f0a71bbfd433e3aa7))
* **vita:** map render kinds to manifest sprites ([ff6e711](https://github.com/pythoninthegrass/megabonk_mods/commit/ff6e711c5c48a29b10c121dbcb09aca536f3ad0a))
* **vita:** match the boss quad to the Lil Bark art aspect ([23a0fde](https://github.com/pythoninthegrass/megabonk_mods/commit/23a0fde41d8ae06bf719625c9407af4085c54e08))
* **vita:** measure paired combat frame intervals on macOS and Vita3K ([a2b84cd](https://github.com/pythoninthegrass/megabonk_mods/commit/a2b84cd4feddf97727fadbd9726d90b9170e6306))
* **vita:** merge offline parity into main ([e2d3740](https://github.com/pythoninthegrass/megabonk_mods/commit/e2d374041dce2f73e5a0c95457a145acd3e340fd))
* **vita:** open every map and tier on harness builds ([32dbdd5](https://github.com/pythoninthegrass/megabonk_mods/commit/32dbdd5d9dbaa5fa3ac47df93eeffadddd56c5bb))
* **vita:** play multi-stage Forest tiers with portals and scaled stage bosses ([a44b9d5](https://github.com/pythoninthegrass/megabonk_mods/commit/a44b9d5115febae16b6615da3557cdee95f823cf))
* **vita:** profile combat at up to 1000 enemies ([513985b](https://github.com/pythoninthegrass/megabonk_mods/commit/513985b1f94507fe72756409f1b183bb53645eff))
* **vita:** read offline starter stats from the generated content tables ([759d9cf](https://github.com/pythoninthegrass/megabonk_mods/commit/759d9cf370f0f3610bbd9738c7afdd3be3f6c2f5))
* **vita:** render Orbit through GXM and verify Vulkan output ([c6b4fe2](https://github.com/pythoninthegrass/megabonk_mods/commit/c6b4fe2d1fe8d09da62508850b72cedbd4c9df3f))
* **vita:** render the offline preview with the PC third-person camera ([a637fff](https://github.com/pythoninthegrass/megabonk_mods/commit/a637fffe48feb20b629e3e6253f337ee9ff6932c))
* **vita:** replace the spike upgrades with OpenBonk-style level-up offers ([2315261](https://github.com/pythoninthegrass/megabonk_mods/commit/2315261617f42d2291c84f867f326114fdb57183))
* **vita:** run GXM combat with runtime input and verify emulator controls ([0642ed9](https://github.com/pythoninthegrass/megabonk_mods/commit/0642ed93cd4fb19d4ca5b9a46ea8cd1d9a39af7b))
* **vita:** run shared combat loop natively on macOS with SDL2 ([5f16c8c](https://github.com/pythoninthegrass/megabonk_mods/commit/5f16c8c4c853d47d575df429b4170319d8d5d2e4))
* **vita:** simulate the Forest Wireless Dagger ([408a310](https://github.com/pythoninthegrass/megabonk_mods/commit/408a310fc2e38813780062cc7fea03fed9c3413f))
* **vita:** size offline actor sprites from PC Forest measurements ([26cf20e](https://github.com/pythoninthegrass/megabonk_mods/commit/26cf20ed14b69e2bfee170e07ea20c8bddf88cc8))
* **vita:** size the offline Fox from the PC model ([28fc972](https://github.com/pythoninthegrass/megabonk_mods/commit/28fc97247c3042e886ecf97e960237e6185af448))
* **vita:** start any character on harness builds without ownership ([07b4a73](https://github.com/pythoninthegrass/megabonk_mods/commit/07b4a73ce76e772f2fecd9560c1a8ace3f9d7a61))
* **vita:** tilt the offline preview camera with the right stick ([98c5da3](https://github.com/pythoninthegrass/megabonk_mods/commit/98c5da3afda8437f334e1044d44806cf90d8fd68))
* **vita:** verify a portable vita-runtime scene in Vita3K ([e82aab7](https://github.com/pythoninthegrass/megabonk_mods/commit/e82aab7459bdea342243047208fcbad8b88850a4))
* **vita:** walk off ledges and take stock fall damage in the offline preview ([38c1119](https://github.com/pythoninthegrass/megabonk_mods/commit/38c1119acbc76aeb8d29356444859c58fd8d94e6))
* **vita:** widen offline ghosts and shrink the boss sprite ([35b89c2](https://github.com/pythoninthegrass/megabonk_mods/commit/35b89c2f6ec215f7234736b525e73bef4fea0f37))


### Bug Fixes

* **console:** keep a console freeze frozen after close ([1bfd43f](https://github.com/pythoninthegrass/megabonk_mods/commit/1bfd43fe62f299fa3b6496af72a0cd686c14a8ff))
* **harness:** cap gold at 2,000,000,000 and apply large changes in chunks ([f829172](https://github.com/pythoninthegrass/megabonk_mods/commit/f829172c3752f2b69f6504dab5a774856b815721))
* **harness:** reject gold commands on a destroyed player ([c680441](https://github.com/pythoninthegrass/megabonk_mods/commit/c680441e7f0586a1dc775c9209c1b21c3ced5de3))
* **kf1:** decode terrain visibility at the heightmap stride ([7d1d73a](https://github.com/pythoninthegrass/megabonk_mods/commit/7d1d73a004c80834b93e7ed07be40e4fe24aa808))
* **kf1:** draw only the Mountain Pass terrain quads the export marks visible ([f99bb7e](https://github.com/pythoninthegrass/megabonk_mods/commit/f99bb7e4d3be8ec01272661751b34c799a3dbffa))
* **kf1:** drop Mountain Pass collision the level never draws ([f4f98df](https://github.com/pythoninthegrass/megabonk_mods/commit/f4f98dfb7b79340196e2f3eab42e7089547fdff9))
* **kf1:** fence Mountain Pass players at the collision the game loads ([23c2b42](https://github.com/pythoninthegrass/megabonk_mods/commit/23c2b4260c14c9eb8d7afb1fb40e8bb236ce7a48))
* **kf1:** give kf1:oracle-build the command it never had ([2c47a93](https://github.com/pythoninthegrass/megabonk_mods/commit/2c47a931b92770f9744a1f69204f401ca90cca4b))
* **kf1:** head inland along the fall direction and gate it per level ([bfbab94](https://github.com/pythoninthegrass/megabonk_mods/commit/bfbab940defc27c7e5c84df3f430d6fd86ba02bd))
* **kf1:** hide the stock horizon skirt on the Mountain Pass level ([10f998f](https://github.com/pythoninthegrass/megabonk_mods/commit/10f998f113c3b2d0b335400ab9611ffa20a52b6b))
* **kf1:** keep authored pickups reachable on drawn ground ([6d4eac3](https://github.com/pythoninthegrass/megabonk_mods/commit/6d4eac38a508f86cd5a512148aa9071b7cf36aca))
* **kf1:** keep authored pickups reachable on drawn ground ([312fd19](https://github.com/pythoninthegrass/megabonk_mods/commit/312fd192e6f5956156a5958238183314ded8e90e))
* **kf1:** keep Mountain Pass spots where the player can walk ([dc234ad](https://github.com/pythoninthegrass/megabonk_mods/commit/dc234ad263ecf64d90f66d59dce34de09f39231d))
* **kf1:** keep sky-zone props too small to be backdrops in the world ([0faed66](https://github.com/pythoninthegrass/megabonk_mods/commit/0faed6627f8c32b17359b288a07f25339e8bed26))
* **kf1:** keep the alpha that discards a card's keyed background ([6aee8ae](https://github.com/pythoninthegrass/megabonk_mods/commit/6aee8aed79b1cd76503a58294568630a54c922a1))
* **kf1:** keep the terrain ground layer at its own coverage ([ddf05bf](https://github.com/pythoninthegrass/megabonk_mods/commit/ddf05bffd28b358cbc1747cccb74a07ea7fd06e9))
* **kf1:** keep the valley veil behind world geometry ([b1a0f4e](https://github.com/pythoninthegrass/megabonk_mods/commit/b1a0f4e00e475870e918b915c76a6420ca5f0372))
* **kf1:** light the terrain's additive splat layers with the zone ([5734962](https://github.com/pythoninthegrass/megabonk_mods/commit/5734962c366d6579218fa4148d81ee1f65f673f8))
* **kf1:** preserve the fir cards’ authored cutout mode ([65edde5](https://github.com/pythoninthegrass/megabonk_mods/commit/65edde53872f082c5b6691587a9ff4a5686139e7))
* **kf1:** read brush textures exported into group folders ([cb57680](https://github.com/pythoninthegrass/megabonk_mods/commit/cb57680889897b23ae500bc169fbc6013e4089e3))
* **kf1:** read the port camera's field of view from the running game ([602c1d9](https://github.com/pythoninthegrass/megabonk_mods/commit/602c1d9a869b1b3494b77f1449d891de44ac1f19))
* **kf1:** recover Mountain Pass static and brush material sources ([14a8d34](https://github.com/pythoninthegrass/megabonk_mods/commit/14a8d3476bdca584f9b4caff1792d8ddbdd95b34))
* **kf1:** remove collision from undrawn Mountain Pass terrain the player cannot reach ([b8f2f48](https://github.com/pythoninthegrass/megabonk_mods/commit/b8f2f4825953d473076afe6000ca53112e66bf0a))
* **kf1:** remove terrain collision beyond the Mountain Pass dark border ([954de04](https://github.com/pythoninthegrass/megabonk_mods/commit/954de04d45cd73cbb16daff36a57400affb77616))
* **kf1:** reproduce Mountain Pass surface material behavior ([457d4e4](https://github.com/pythoninthegrass/megabonk_mods/commit/457d4e457a0a06fa434ef7ca441e410b38fa89b6))
* **kf1:** restore prop textures and match level scale to player height ([f3a97d6](https://github.com/pythoninthegrass/megabonk_mods/commit/f3a97d607ecb4a1c47049b9a559a5196c3d4d1a0))
* **kf1:** restore the Mountain Pass valley veil ([256b4cc](https://github.com/pythoninthegrass/megabonk_mods/commit/256b4cceb9341c7d18bee568db792f9dd4edebc8))
* **kf1:** scale terrain fog by the layer weight so summed passes add it once ([658dde4](https://github.com/pythoninthegrass/megabonk_mods/commit/658dde41f2414244648ee5fd03f6f6f1d1070299))
* **kf1:** scope oracle capture cleanup to its Wine prefix ([84f1834](https://github.com/pythoninthegrass/megabonk_mods/commit/84f1834564dda9b366d5b3a0189383c97d8c2c4b))
* **kf1:** skip anchors on faces too steep to stand on ([10c1ce8](https://github.com/pythoninthegrass/megabonk_mods/commit/10c1ce8b3ce3047113d127305c5d4e10d225ef7a))
* **kf1:** store hand-picked vertex colors linear ([112e290](https://github.com/pythoninthegrass/megabonk_mods/commit/112e29014bcf4d3923571d02817d23714d8b2529))
* **kf1:** use 32-bit indices for meshes over 65535 vertices ([929ced7](https://github.com/pythoninthegrass/megabonk_mods/commit/929ced7311bece517b44c1e456dbfcc63404b424))
* **kf1:** veil the valley floor with both sky fog ring copies ([78d2769](https://github.com/pythoninthegrass/megabonk_mods/commit/78d276921a8047a7b74ee7dec33c56cdb717b899))
* **kf1:** verify unattended Mountain Pass pose replays ([1a669b9](https://github.com/pythoninthegrass/megabonk_mods/commit/1a669b941a591c638c16f301a2cd07a9facb8d21))
* **lift:** count an indirect call as net zero in the frame proof ([2b10416](https://github.com/pythoninthegrass/megabonk_mods/commit/2b10416792a4b801588397a7cda8ecaf7ed6317b))
* **lift:** key scored shards on the lifter and tool timeout ([ac31d4d](https://github.com/pythoninthegrass/megabonk_mods/commit/ac31d4d3e5e38c5f6bdec818bad8464cbb87aac8))
* **lift:** license a proven-balanced BRANCHIND only for a memory-read target ([4c7fd88](https://github.com/pythoninthegrass/megabonk_mods/commit/4c7fd884c51f9840b66415c92a5e570b8f7046c3))
* **lift:** lower a register plus cptr as an integer displacement ([d9d50b6](https://github.com/pythoninthegrass/megabonk_mods/commit/d9d50b60c2b38eb37c0197aaf87805a28558c6f0))
* **lift:** name the gate that refused a BRANCHIND ([b5ee002](https://github.com/pythoninthegrass/megabonk_mods/commit/b5ee00260562facd36a883d44d60749d85c90630))
* **lift:** preserve complete dump rows after tool timeouts ([7a7b6fc](https://github.com/pythoninthegrass/megabonk_mods/commit/7a7b6fcd43d6a12010b33e63122f2b3533c812bf))
* **lift:** require a guarded straight-line span for an evidence switch ([3959f81](https://github.com/pythoninthegrass/megabonk_mods/commit/3959f81de3f0a706f9cd3614d8b08b01f22bc454))
* **mod:** let the kf1 pack keep its own surface shader ([9acbfb9](https://github.com/pythoninthegrass/megabonk_mods/commit/9acbfb9906285fe60d488d3a20ea41b00d11d430))
* **repair:** normalize doorstop paths that point outside the game folder ([69eaaf3](https://github.com/pythoninthegrass/megabonk_mods/commit/69eaaf3b0519049509086cd6393fbe42a52cc262))
* **scripts:** keep the KF1 boss portal at regular size ([25f7706](https://github.com/pythoninthegrass/megabonk_mods/commit/25f7706ded79023270a0ec2afb2aea05059fe931))
* **scripts:** reuse the Warehouse boss portal scale and hidden parts for KF1 ([b765d33](https://github.com/pythoninthegrass/megabonk_mods/commit/b765d3301e6a967cfb279c44a03e4928bd32d337))
* **steamstub:** answer as no client when init is made to fail ([738d7ac](https://github.com/pythoninthegrass/megabonk_mods/commit/738d7ac94ab9ee5ccb23e8f4ee4db38602e8de05))
* **steamstub:** name the artifact an install copies ([2da66c2](https://github.com/pythoninthegrass/megabonk_mods/commit/2da66c29aca1c7839256c253792e12d3228cb9a6))
* **steamstub:** re-deploy the stub when the artifact was rebuilt ([c480276](https://github.com/pythoninthegrass/megabonk_mods/commit/c480276aee360258a6a56c537480a1f2eafd675d))
* **taskfile:** probe the app bundle layout when resolving the Unity editor ([9cfa57f](https://github.com/pythoninthegrass/megabonk_mods/commit/9cfa57f78f9efef2ed38978fc6541ad04f22e1bf))
* **taskfile:** resolve the Unity editor instead of hardcoding it ([0563458](https://github.com/pythoninthegrass/megabonk_mods/commit/056345874f51ddd6c7d90e9222ec61578137f4c9))
* **tests:** stop the runtime probe timeout test racing dlopen under load ([c69aa0d](https://github.com/pythoninthegrass/megabonk_mods/commit/c69aa0dedf1448b090ea4c34cc82a16f0c93ffb5))
* **vita:** anchor the player billboard to the terrain and stop the macOS accent menu ([df600ee](https://github.com/pythoninthegrass/megabonk_mods/commit/df600eed3ee89da39fdf366501d540407a3e9375))
* **vita:** launch each character's jump at twice its JumpHeight ([11621c9](https://github.com/pythoninthegrass/megabonk_mods/commit/11621c93a7b9486759990797e2f1021fad462a23))
* **vita:** launch the preview jump at the shipped 20 m/s ([452ebcc](https://github.com/pythoninthegrass/megabonk_mods/commit/452ebcc8f29beae58f1e85e5ac47191fae34ca7a))
* **vita:** name the selected map on the character screen confirm prompt ([ac26a39](https://github.com/pythoninthegrass/megabonk_mods/commit/ac26a3952eaf56f45447bbe23736f6b3937a76dc))
* **vita:** pace desktop combat with monotonic deadlines ([4231a95](https://github.com/pythoninthegrass/megabonk_mods/commit/4231a95e569e1860b679ef79ff02d2f42e16919d))

## [0.2.0](https://github.com/pythoninthegrass/megabonk_mods/compare/v0.1.0...v0.2.0) (2026-11-09)


### Features

* **ci:** add path-filtered Thunderstore build and approved publish workflow ([63bc8a0](https://github.com/pythoninthegrass/megabonk_mods/commit/63bc8a0de98f2ad3f11eee4c07c45979ddd64072))
* **mcp:** package the harness as an installable megabonk-mcp command ([7191421](https://github.com/pythoninthegrass/megabonk_mods/commit/71914210b781b914e527f35d632c37c9c6c8ca75))
* **mcp:** register the server through uvx ([266bfab](https://github.com/pythoninthegrass/megabonk_mods/commit/266bfab2278df80b73b0aa0f13a0c8b7eae247fb))
* **site:** add searchable player wiki ([b3a5c5f](https://github.com/pythoninthegrass/megabonk_mods/commit/b3a5c5f85527138e76af5ac757a09f5de43550ab))
* **site:** link docs from showcase navigation ([cd0413f](https://github.com/pythoninthegrass/megabonk_mods/commit/cd0413fb3cbd7bbfe64a668007fc16dd1711e257))
* **thps:** add grind rails to the east deck ledge ([33ff224](https://github.com/pythoninthegrass/megabonk_mods/commit/33ff224a88a0eeaa4f18242982e328df0ca730db))
* **wine:** automate BepInEx runtime repair after r2modmac apply ([22ede08](https://github.com/pythoninthegrass/megabonk_mods/commit/22ede080775ef8fe42663260ff0c6d06bb99d07d))


### Bug Fixes

* **ci:** run Thunderstore gate tooling from the workflow commit ([12a3773](https://github.com/pythoninthegrass/megabonk_mods/commit/12a37734ef634beaa6a49e34db321a2b81b85233))
* **site:** link setup to wiki guide and public release ([2538f19](https://github.com/pythoninthegrass/megabonk_mods/commit/2538f1925681f17d68bcb1c2239f81574838720e))
* **site:** use home slug for wiki landing page ([f513448](https://github.com/pythoninthegrass/megabonk_mods/commit/f513448354b6dabb161f7358aeb9ec8257b239f6))
* **wine:** distinguish unchanged installs from completed repairs ([1f0fdad](https://github.com/pythoninthegrass/megabonk_mods/commit/1f0fdad4fdd235bd0b05959dc8c681bc05af82fe))
* **wine:** log repair details and keep success output quiet ([682c8c6](https://github.com/pythoninthegrass/megabonk_mods/commit/682c8c6014f91f49aaecdea0ff037df25c1855cb))

## 0.1.0

Initial development baseline for Megabonk Level Editor.

### Create and play

- In-game editor with terrain and object tools, asset palette, undo/redo, save/load
  and from-scratch level creation.
- Versioned JSON level format (schema v4), authored spawns, randomized
  interactables, custom music and Map Selection thumbnail/biome sidecars.
- Bramblecrown Hill starter level and optional local Warehouse authoring workflow.

### Console and development tools

- Tilde console with completion, persistent history, fuzzy search and music controls.
- CLI and MCP harness for editor input, screenshots, player/run controls and
  performance diagnostics; debug/cheat commands require development mode.
- Runtime MP3 playback and optional local asset-pack support.

### Runtime and packaging

- Current plugin targets BepInEx 6 IL2CPP and the Windows game build, including
  Proton/Linux and Wine/macOS. Native Linux mod support remains unverified.
- Runtime-only Thunderstore-format package with NLayer and its license; levels,
  game references, packs and music are not included.
- Go standalone installer and Linux, Windows and macOS packaging tools are retained
  for the legacy MelonLoader runtime, not the current BepInEx plugin.
- Developer/player guides and the megabonkmod.party showcase.

Optional proprietary-derived assets stay local; this baseline does not authorize
their redistribution or announce a public package release.
