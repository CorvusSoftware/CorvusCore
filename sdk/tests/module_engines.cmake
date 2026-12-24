# CorvusCore - CorvusSoftware
# Copyright (C) 2026 CorvusSoftware
# SPDX-License-Identifier: AGPL-3.0-only

# Un module CorvusAPI n'embarque que son moteur. Le moteur GB/GBC vit dans
# corvuscore::cgb et le moteur GBA dans corvuscore::gba ; les noms décorés
# suffisent, sans dépendre de l'option de décodage propre à chaque nm.
#
# cmake -DNM=... -DMODULE=... -DEXPECTED=cgb -DFORBIDDEN=gba -P module_engines.cmake
execute_process(COMMAND "${NM}" "${MODULE}"
    OUTPUT_VARIABLE symbols RESULT_VARIABLE result ERROR_VARIABLE error)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Lecture des symboles impossible : ${error}")
endif()
# Sans ce contrôle, un module sans table de symboles passerait toujours.
if(NOT symbols MATCHES "10corvuscore3${EXPECTED}")
    message(FATAL_ERROR "Moteur corvuscore::${EXPECTED} introuvable dans ${MODULE}")
endif()
if(symbols MATCHES "[^\n]*10corvuscore3${FORBIDDEN}[^\n]*")
    message(FATAL_ERROR "${MODULE} embarque aussi corvuscore::${FORBIDDEN} : ${CMAKE_MATCH_0}")
endif()
