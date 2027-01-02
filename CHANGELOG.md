# Changelog

## [0.3.0](https://github.com/pythoninthegrass/megabonk_mods/compare/v0.2.0...v0.3.0) (2027-01-02)


### Features

* **conker:** add the Conker Colors extraction and pack pipeline ([f817a0b](https://github.com/pythoninthegrass/megabonk_mods/commit/f817a0be3d9efb8c11ecb4ca42e4a9757ab57501))
* **harness:** add gold command to read or set the player's gold ([ba891b7](https://github.com/pythoninthegrass/megabonk_mods/commit/ba891b7afe3c262a634dda1260b4d4e9f50d1480))
* **harness:** add press-button command pressing a stock UI button by name ([89ca613](https://github.com/pythoninthegrass/megabonk_mods/commit/89ca61364d544c1bc89717344777ccd71f126c91))
* **harness:** add silver command to read or set the profile's silver ([7bc0186](https://github.com/pythoninthegrass/megabonk_mods/commit/7bc018666767fd17630c84e75ccf9fa8122cf74c))
* **harness:** add spawn-enemy and final-stage commands ([a4e0943](https://github.com/pythoninthegrass/megabonk_mods/commit/a4e09432bfb76597bf1ad023b2a537f6fcfe4ad3))
* **harness:** add ui-buttons command listing the game's own UI buttons ([8e1f815](https://github.com/pythoninthegrass/megabonk_mods/commit/8e1f815b18553bdf00ae56c41a02daffb04be852))
* **harness:** dump the measured Desert noise grid and mesh vertices ([f29651c](https://github.com/pythoninthegrass/megabonk_mods/commit/f29651c9514aaec2ce6f76198382e81bb0ae8465))
* **harness:** expose run gold through the CLI, MCP and console ([9dd68d9](https://github.com/pythoninthegrass/megabonk_mods/commit/9dd68d993f4af5aedba9448f874c32a82f769d94))
* **harness:** report the stock screen and open window in state ([ba6b031](https://github.com/pythoninthegrass/megabonk_mods/commit/ba6b0318179a53bab62723afeacd34df7d7a1a9c))
* **harness:** wire the silver command into run.py, MCP and the console ([d211b93](https://github.com/pythoninthegrass/megabonk_mods/commit/d211b935ad5dcbd24958f87cefe6c6b6136f2218))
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
* **lift:** export typed il2cpp API functions from the linked arm64 image ([bc1e629](https://github.com/pythoninthegrass/megabonk_mods/commit/bc1e62997a071a6971e8f7e8c644da996bae8515))
* **lift:** provide locale, file, thread, semaphore and signal-set services reached by il2cpp_init ([601ea23](https://github.com/pythoninthegrass/megabonk_mods/commit/601ea236204a93e2e175665deb3c11b01f2fb3a6))
* **lift:** provide macOS platform services for the lifted image's startup path ([828c543](https://github.com/pythoninthegrass/megabonk_mods/commit/828c543fb5cf709b809e5921f8dec0b445a06271))
* **lift:** run the ELF startup hooks when the rebuilt image loads ([f9fce09](https://github.com/pythoninthegrass/megabonk_mods/commit/f9fce098357b4e528718ad6591a6e13add93075a))
* **mcp:** add spawn_enemy and final_stage tools ([7dd2cc4](https://github.com/pythoninthegrass/megabonk_mods/commit/7dd2cc496bd8f99b47b4e0f75963f71aa591779d))
* **mod:** allow the fox dev character for scale comparison ([fec2ee5](https://github.com/pythoninthegrass/megabonk_mods/commit/fec2ee5e4a3d21bdb96e41809cb13cd4bd0632be))
* **runtime:** add a bounded shipped IL2CPP gate ([9159c26](https://github.com/pythoninthegrass/megabonk_mods/commit/9159c265a555b0789d9930b7720c231362969821))
* **scripts:** add an Unreal Engine 3 package header reader ([f3846b7](https://github.com/pythoninthegrass/megabonk_mods/commit/f3846b753d2ec9322bfe10c78aa5fced5e83181e))
* **scripts:** convert the Killing Floor 1 Mountain Pass export ([387ce38](https://github.com/pythoninthegrass/megabonk_mods/commit/387ce38271d3765435e835017aba88770d074e9a))
* **vita:** add a script that renders the Lil Bark and Fox sprites ([3d91344](https://github.com/pythoninthegrass/megabonk_mods/commit/3d91344f9978d859b6a1574cb420febc189b6e8b))
* **vita:** add charge shrines to the offline preview ([06f5e53](https://github.com/pythoninthegrass/megabonk_mods/commit/06f5e534509b81101ce7ee3804395521974934e8))
* **vita:** add CL4NK with the Revolver, silver and quest purchases ([15c5ce2](https://github.com/pythoninthegrass/megabonk_mods/commit/15c5ce2abea2d6b6e6e4807fc428191777d76142))
* **vita:** add debug-only command queue with state reply ([5079c75](https://github.com/pythoninthegrass/megabonk_mods/commit/5079c752197c673dabef68f91bf0b9f31e1e767e))
* **vita:** add Fox with the Firestaff as a second offline starter ([eccfa11](https://github.com/pythoninthegrass/megabonk_mods/commit/eccfa115c772bf1792ad410dc7cc0e30710f535c))
* **vita:** add freeze and resume to the harness ([fbb299d](https://github.com/pythoninthegrass/megabonk_mods/commit/fbb299db0a3d05b85b519ce43bae839c9de5faba))
* **vita:** add gameplay commands to the debug harness ([e7b3928](https://github.com/pythoninthegrass/megabonk_mods/commit/e7b3928363c3c96c4575c1274be917adf581ed50))
* **vita:** add gold and item chests to the offline preview ([3de0315](https://github.com/pythoninthegrass/megabonk_mods/commit/3de0315ca221bae38cba9a5a099c2a52bf873ca6))
* **vita:** add Graveyard and the Desert grave chain to the offline preview ([b3b4537](https://github.com/pythoninthegrass/megabonk_mods/commit/b3b453774efbf2afb6451107db6b1b34dbe56d46))
* **vita:** add map to load-level and an encounter interact type ([05f06b0](https://github.com/pythoninthegrass/megabonk_mods/commit/05f06b0b0f247099268a85ca945ff50d318a464b))
* **vita:** add map-aware unlock gates and a Desert slice to the offline preview ([8192c17](https://github.com/pythoninthegrass/megabonk_mods/commit/8192c1735a4e2953ada236cc08abce5c7f8edae9))
* **vita:** add offline starter preview and validate the content catalog ([8600363](https://github.com/pythoninthegrass/megabonk_mods/commit/86003630f6b6ca5cbdc0aa340de813ee3b340351))
* **vita:** add quest and unlock screens ([b977855](https://github.com/pythoninthegrass/megabonk_mods/commit/b977855b1a214dedfc38993d2485728e093958a2))
* **vita:** add reroll, skip and banish to the level-up screen ([4dcdf84](https://github.com/pythoninthegrass/megabonk_mods/commit/4dcdf84e8da830efd27a2c82aca2d35fcc7805ca))
* **vita:** add run setup commands to the offline preview harness ([a3cc91a](https://github.com/pythoninthegrass/megabonk_mods/commit/a3cc91a9840e5a3c275b0ea8467dc26bbe6c4bf6))
* **vita:** add the Bone, Bow, Axe and Shotgun weapons ([2e64af9](https://github.com/pythoninthegrass/megabonk_mods/commit/2e64af9d397731dada273b387ebe91f24d7cbfda))
* **vita:** add the gated tomes and pots to the offline preview ([bdc4dc6](https://github.com/pythoninthegrass/megabonk_mods/commit/bdc4dc6ccef04b1071a3b8f34264b841bfba5ada))
* **vita:** add the Graveyard crypt route ([13d2b46](https://github.com/pythoninthegrass/megabonk_mods/commit/13d2b46650adc9ae85512e11c7e313c0aba0019f))
* **vita:** add the pressed shrines to the offline preview ([672a21b](https://github.com/pythoninthegrass/megabonk_mods/commit/672a21bad1d7957f40f995848c60ee3630ace5f7))
* **vita:** add the silver shop and stock silver income ([1eda19e](https://github.com/pythoninthegrass/megabonk_mods/commit/1eda19e7f7a16a8f58b35b2f08dc5b0dcd96f732))
* **vita:** add the Tier 3 final-boss portal, arena and clear record ([d3c37a8](https://github.com/pythoninthegrass/megabonk_mods/commit/d3c37a8425a45837a1f58e40190f88bb18e8481b))
* **vita:** add weapon slots and a shared weapon framework ([cc52fac](https://github.com/pythoninthegrass/megabonk_mods/commit/cc52faca121a6002eabc3244b48ee5053d5d83d7))
* **vita:** aim offline preview weapons at the nearest enemy ([39421c6](https://github.com/pythoninthegrass/megabonk_mods/commit/39421c6c92583c2376530741d8d9f76609496433))
* **vita:** aim weapons with the PC target-selection rule ([9901c7b](https://github.com/pythoninthegrass/megabonk_mods/commit/9901c7b074ca2c9dcbc2dcd3e237d1b365232d4b))
* **vita:** apply offensive stats and the stock XP curve in the offline preview ([a553cec](https://github.com/pythoninthegrass/megabonk_mods/commit/a553cec9f32ab107abe2b507b369575da7053a47))
* **vita:** apply the playable characters' passives in the offline preview ([80151e4](https://github.com/pythoninthegrass/megabonk_mods/commit/80151e41f97b34ba472cd940580c0418e9bc1940))
* **vita:** apply the stat items in the offline preview ([042391b](https://github.com/pythoninthegrass/megabonk_mods/commit/042391b23ac34506fa8397b46cfbc3cb07b6474d))
* **vita:** break down combat frame timing ([4f8ad5c](https://github.com/pythoninthegrass/megabonk_mods/commit/4f8ad5c3105f2cbcaa7fea83474f794dfd6b7112))
* **vita:** build a playable Forest graybox run ([518dd2a](https://github.com/pythoninthegrass/megabonk_mods/commit/518dd2a0ef0ef6f587a4a1579d614ae01105de5f))
* **vita:** choose Desert on the character screen and save its clears ([0cc7dc1](https://github.com/pythoninthegrass/megabonk_mods/commit/0cc7dc15ff8f08e2467315f0f0b51307304341ad))
* **vita:** complete the boss, survival and shrine quests ([894d804](https://github.com/pythoninthegrass/megabonk_mods/commit/894d8047b8effa4b738cade4545c1ef07ec47528))
* **vita:** complete the damage source kill quests ([0aed81a](https://github.com/pythoninthegrass/megabonk_mods/commit/0aed81a203149a38000997395c7c43cb8a35bf7a))
* **vita:** complete the three unlock quests from run events ([c401d40](https://github.com/pythoninthegrass/megabonk_mods/commit/c401d406807e45b50d3df6c800ab2230323f40c6))
* **vita:** count run stats and complete the counter and build quests ([ee3ef60](https://github.com/pythoninthegrass/megabonk_mods/commit/ee3ef60a5e76f559a2e5838cb060de29701b9b46))
* **vita:** decode user PNGs and draw the player sprite as a textured billboard ([09771aa](https://github.com/pythoninthegrass/megabonk_mods/commit/09771aae97e92b23ad1871373ee424c045396c4a))
* **vita:** draw Calcium's Dad and Ghostham from the game's models ([f607b41](https://github.com/pythoninthegrass/megabonk_mods/commit/f607b41d16a5a4828646aa027463a564154cb6e0))
* **vita:** draw Desert scenery from local art ([c5af428](https://github.com/pythoninthegrass/megabonk_mods/commit/c5af428d2925b684af6ef909f8806d3e4120e601))
* **vita:** draw Graveyard spawns from the measured pool ([1504bf4](https://github.com/pythoninthegrass/megabonk_mods/commit/1504bf44cf07ed089cf5f507a1fb3b604bfa4b4e))
* **vita:** draw the Desert heightfield ([9e2ae84](https://github.com/pythoninthegrass/megabonk_mods/commit/9e2ae843dca0bec03752c2baae8f9c82d02b2d99))
* **vita:** draw the Mummy, Scorpion and Greater Ghost from the game's models ([014ffa7](https://github.com/pythoninthegrass/megabonk_mods/commit/014ffa70c5f75952e66061cb3c50e49dd310e381))
* **vita:** extend the offline save record for quests, purchases and toggles ([e7983a3](https://github.com/pythoninthegrass/megabonk_mods/commit/e7983a3981922eb49cb82cfd224d6d40cd2c94a1))
* **vita:** fail VPK builds that contain the harness and document it ([af470de](https://github.com/pythoninthegrass/megabonk_mods/commit/af470de3941ae089461b9e09124de5bbd0db1d05))
* **vita:** freeze the user-supplied asset manifest from the reference art ([a209618](https://github.com/pythoninthegrass/megabonk_mods/commit/a2096186251458222f05fda54a25c40735c97bf1))
* **vita:** generate the offline preview tables from the content catalog ([b8f2c3a](https://github.com/pythoninthegrass/megabonk_mods/commit/b8f2c3a4212af9eafec3b526063ab3d17a7575c3))
* **vita:** generate the stock Desert heightfield ([fd90b3f](https://github.com/pythoninthegrass/megabonk_mods/commit/fd90b3fe1a9bdd469552df3d51e4f972b5d12d35))
* **vita:** give the Forest stage bosses their PC health in the offline preview ([0dd17be](https://github.com/pythoninthegrass/megabonk_mods/commit/0dd17be00a576b0584ec0784ef1d8771dd57e8c9))
* **vita:** jump with Cross in the offline preview ([a662067](https://github.com/pythoninthegrass/megabonk_mods/commit/a6620674ff0a2042a1e6964b3de5e50327e31474))
* **vita:** load the user asset directory from ux0:data with a graybox fallback ([03d4056](https://github.com/pythoninthegrass/megabonk_mods/commit/03d405618f8956ef7bf1061f0a71bbfd433e3aa7))
* **vita:** map render kinds to manifest sprites ([ff6e711](https://github.com/pythoninthegrass/megabonk_mods/commit/ff6e711c5c48a29b10c121dbcb09aca536f3ad0a))
* **vita:** match the boss quad to the Lil Bark art aspect ([23a0fde](https://github.com/pythoninthegrass/megabonk_mods/commit/23a0fde41d8ae06bf719625c9407af4085c54e08))
* **vita:** measure paired combat frame intervals on macOS and Vita3K ([a2b84cd](https://github.com/pythoninthegrass/megabonk_mods/commit/a2b84cd4feddf97727fadbd9726d90b9170e6306))
* **vita:** measure the preview's textured sprite budget ([5ffc7f7](https://github.com/pythoninthegrass/megabonk_mods/commit/5ffc7f7efa37d69683e87b2a129d00e49ae904e9))
* **vita:** merge offline parity into main ([e2d3740](https://github.com/pythoninthegrass/megabonk_mods/commit/e2d374041dce2f73e5a0c95457a145acd3e340fd))
* **vita:** open every map and tier on harness builds ([32dbdd5](https://github.com/pythoninthegrass/megabonk_mods/commit/32dbdd5d9dbaa5fa3ac47df93eeffadddd56c5bb))
* **vita:** pause the offline run on Start ([45904c1](https://github.com/pythoninthegrass/megabonk_mods/commit/45904c18539456f4b10c43278dbd3e59fec1645d))
* **vita:** play Desert runs on the heightfield ([1f1fe74](https://github.com/pythoninthegrass/megabonk_mods/commit/1f1fe745f929fc3b397eeb261677a44a7d0c408e))
* **vita:** play multi-stage Forest tiers with portals and scaled stage bosses ([a44b9d5](https://github.com/pythoninthegrass/megabonk_mods/commit/a44b9d5115febae16b6615da3557cdee95f823cf))
* **vita:** profile combat at up to 1000 enemies ([513985b](https://github.com/pythoninthegrass/megabonk_mods/commit/513985b1f94507fe72756409f1b183bb53645eff))
* **vita:** read offline starter stats from the generated content tables ([759d9cf](https://github.com/pythoninthegrass/megabonk_mods/commit/759d9cf370f0f3610bbd9738c7afdd3be3f6c2f5))
* **vita:** render Desert sand and water from local art ([44a4029](https://github.com/pythoninthegrass/megabonk_mods/commit/44a40291e80a40676f1377dd43136f9775fbb4da))
* **vita:** render Orbit through GXM and verify Vulkan output ([c6b4fe2](https://github.com/pythoninthegrass/megabonk_mods/commit/c6b4fe2d1fe8d09da62508850b72cedbd4c9df3f))
* **vita:** render the offline preview with the PC third-person camera ([a637fff](https://github.com/pythoninthegrass/megabonk_mods/commit/a637fffe48feb20b629e3e6253f337ee9ff6932c))
* **vita:** run GXM combat with runtime input and verify emulator controls ([0642ed9](https://github.com/pythoninthegrass/megabonk_mods/commit/0642ed93cd4fb19d4ca5b9a46ea8cd1d9a39af7b))
* **vita:** run shared combat loop natively on macOS with SDL2 ([5f16c8c](https://github.com/pythoninthegrass/megabonk_mods/commit/5f16c8c4c853d47d575df429b4170319d8d5d2e4))
* **vita:** scale Forest Tier 1 enemies like the PC ([0b30ca3](https://github.com/pythoninthegrass/megabonk_mods/commit/0b30ca32acf57e235be3cfaf83b5b06f839ace17))
* **vita:** simulate the Forest Wireless Dagger ([408a310](https://github.com/pythoninthegrass/megabonk_mods/commit/408a310fc2e38813780062cc7fea03fed9c3413f))
* **vita:** size Desert and Graveyard actors from PC measurements ([106e7e5](https://github.com/pythoninthegrass/megabonk_mods/commit/106e7e59c5854731c0b3db50717ca2f4776ff54a))
* **vita:** size offline actor sprites from PC Forest measurements ([26cf20e](https://github.com/pythoninthegrass/megabonk_mods/commit/26cf20ed14b69e2bfee170e07ea20c8bddf88cc8))
* **vita:** size the offline Fox from the PC model ([28fc972](https://github.com/pythoninthegrass/megabonk_mods/commit/28fc97247c3042e886ecf97e960237e6185af448))
* **vita:** spawn ordinary enemies from the PC credit economy ([1de0e60](https://github.com/pythoninthegrass/megabonk_mods/commit/1de0e60e932b75d3d2108a12d7fb3c518eb78e1d))
* **vita:** start any character on harness builds without ownership ([07b4a73](https://github.com/pythoninthegrass/megabonk_mods/commit/07b4a73ce76e772f2fecd9560c1a8ace3f9d7a61))
* **vita:** stream offline preview sprites by map and loadout ([f5975b5](https://github.com/pythoninthegrass/megabonk_mods/commit/f5975b5ae47f1cf607c30bd06d8e7497f16ece90))
* **vita:** tilt the offline preview camera with the right stick ([98c5da3](https://github.com/pythoninthegrass/megabonk_mods/commit/98c5da3afda8437f334e1044d44806cf90d8fd68))
* **vita:** trigger Golden Glove and Borgar on kills ([dedb286](https://github.com/pythoninthegrass/megabonk_mods/commit/dedb286b63969bd870c725be00763291209c482b))
* **vita:** trigger items on damage, evasion, standing still and death ([e97a2b1](https://github.com/pythoninthegrass/megabonk_mods/commit/e97a2b1857ed93ed00342eb4970ea1b937e4fffa))
* **vita:** trigger the on-hit items ([4c906f6](https://github.com/pythoninthegrass/megabonk_mods/commit/4c906f6290e07360e44355123f886ff622ac7ab1))
* **vita:** trigger the poison, bloodmark, stun and freeze items ([3beccd5](https://github.com/pythoninthegrass/megabonk_mods/commit/3beccd5527a142944c1086cc4a96a468a8695349))
* **vita:** tune the Desert graybox toward the stock look ([4fe0f8b](https://github.com/pythoninthegrass/megabonk_mods/commit/4fe0f8ba4deb6f30588b8c1dc40089772c3c645c))
* **vita:** use PC health and damage units in the offline preview ([b3a30d2](https://github.com/pythoninthegrass/megabonk_mods/commit/b3a30d225e609a31698904c20e393304fc47e25c))
* **vita:** use the PC contact-damage cadence in the offline preview ([3be9360](https://github.com/pythoninthegrass/megabonk_mods/commit/3be936097b727d9944abf72828f16c79d224e71a))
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
* **lint:** pin ruff and make the lint step report violations ([bbdf7ef](https://github.com/pythoninthegrass/megabonk_mods/commit/bbdf7efbf4f549548b6c8c7e15f90387c176c9bc))
* **mod:** let the kf1 pack keep its own surface shader ([9acbfb9](https://github.com/pythoninthegrass/megabonk_mods/commit/9acbfb9906285fe60d488d3a20ea41b00d11d430))
* **scripts:** keep the KF1 boss portal at regular size ([25f7706](https://github.com/pythoninthegrass/megabonk_mods/commit/25f7706ded79023270a0ec2afb2aea05059fe931))
* **scripts:** reuse the Warehouse boss portal scale and hidden parts for KF1 ([b765d33](https://github.com/pythoninthegrass/megabonk_mods/commit/b765d3301e6a967cfb279c44a03e4928bd32d337))
* **site:** import Buffer in the dev API script ([82f7470](https://github.com/pythoninthegrass/megabonk_mods/commit/82f747017a2110815e5242fd4087ed5cdea5bb07))
* **taskfile:** probe the app bundle layout when resolving the Unity editor ([9cfa57f](https://github.com/pythoninthegrass/megabonk_mods/commit/9cfa57f78f9efef2ed38978fc6541ad04f22e1bf))
* **taskfile:** resolve the Unity editor instead of hardcoding it ([0563458](https://github.com/pythoninthegrass/megabonk_mods/commit/056345874f51ddd6c7d90e9222ec61578137f4c9))
* **tests:** stop the runtime probe timeout test racing dlopen under load ([c69aa0d](https://github.com/pythoninthegrass/megabonk_mods/commit/c69aa0dedf1448b090ea4c34cc82a16f0c93ffb5))
* **vita:** anchor the player billboard to the terrain and stop the macOS accent menu ([df600ee](https://github.com/pythoninthegrass/megabonk_mods/commit/df600eed3ee89da39fdf366501d540407a3e9375))
* **vita:** build the Forest desktop fixture without the offline player height ([61235fd](https://github.com/pythoninthegrass/megabonk_mods/commit/61235fd4d0f44c788989420f84c36fde154b9810))
* **vita:** calibrate Graveyard actor heights from fixed-camera captures ([addf171](https://github.com/pythoninthegrass/megabonk_mods/commit/addf171f18f6af53f34440e1d7cb1e23b149ea3f))
* **vita:** count missed vblanks across the counter wrap ([8721482](https://github.com/pythoninthegrass/megabonk_mods/commit/87214828649f566e452d876b6051bdc620a6bd5e))
* **vita:** drop pot XP and health instead of paying them at once ([5659e4f](https://github.com/pythoninthegrass/megabonk_mods/commit/5659e4fb0f0da0fb58c12d93d9e4b519ec317bbe))
* **vita:** fight EntStage3 in the Forest final arena ([e2c7eb0](https://github.com/pythoninthegrass/megabonk_mods/commit/e2c7eb094c6cc3a1c58accfb713ea6568e5ecea3))
* **vita:** fight Pharaoh3 in the Desert final arena ([438a018](https://github.com/pythoninthegrass/megabonk_mods/commit/438a018e78793450665a89481e36e6f5ecb5c25f))
* **vita:** give overtime ghosts no stun or freeze ([8aa2d1d](https://github.com/pythoninthegrass/megabonk_mods/commit/8aa2d1dd37d84a69e4f6a5e7fe219a3a3950b0b2))
* **vita:** launch each character's jump at twice its JumpHeight ([11621c9](https://github.com/pythoninthegrass/megabonk_mods/commit/11621c93a7b9486759990797e2f1021fad462a23))
* **vita:** launch the preview jump at the shipped 20 m/s ([452ebcc](https://github.com/pythoninthegrass/megabonk_mods/commit/452ebcc8f29beae58f1e85e5ac47191fae34ca7a))
* **vita:** name the selected map on the character screen confirm prompt ([ac26a39](https://github.com/pythoninthegrass/megabonk_mods/commit/ac26a3952eaf56f45447bbe23736f6b3937a76dc))
* **vita:** pace desktop combat with monotonic deadlines ([4231a95](https://github.com/pythoninthegrass/megabonk_mods/commit/4231a95e569e1860b679ef79ff02d2f42e16919d))
* **vita:** report Graveyard enemies in the debug harness ([6ed214c](https://github.com/pythoninthegrass/megabonk_mods/commit/6ed214c809c693f478b38cb9a2522a5e89c33ff7))
* **vita:** reserve room for SCE metadata when linking ([8d3f499](https://github.com/pythoninthegrass/megabonk_mods/commit/8d3f499fec31755c6e9aa4168e4d80a31482ba7f))
* **vita:** shorten ghosts to the matched-depth PC length ([1bf8880](https://github.com/pythoninthegrass/megabonk_mods/commit/1bf8880a03105c0f6f2ea92c6268198b53293c72))
* **vita:** stop evasion from failing forced-defeat checks ([447f424](https://github.com/pythoninthegrass/megabonk_mods/commit/447f424325877a766ef33de325206a1de1a5115e))
* **vita:** use shipped Desert and Graveyard encounter stats ([fff9477](https://github.com/pythoninthegrass/megabonk_mods/commit/fff9477d00bbf98b1de7c149f67b43d4562a70d4))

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
