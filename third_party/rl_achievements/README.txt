Recomp Achievements SDK (rl_achievements), RecompLauncher's achievements for recompiled games.

Upstream: https://github.com/elripalda/RecompAchievements
Commit:   89f4c47bbf52bdb0e786273b970b51e8d3a5c075 (its sdk/ folder, without the tests)
License:  LICENSE (Recomp Achievements License 1.0: free for any game); rcheevos and cJSON
          under their own MIT licenses in third_party/.

The only change: CMakeLists.txt ends before the upstream install rules, samples and tests.
