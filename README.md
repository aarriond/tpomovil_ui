# info2_2026 - UI hecha en QT

## Descripción

TPO - código del proyecto de simulación de un auto. Este repo solo contiene el código del proyecto de QT Creator para la UI.

**Para el código del MCUXPRESSO:** https://github.com/aarriond/tpomovil_server  
**Para el desarrollo de hardware:** https://github.com/aarriond/tpomovil_cad  
**Para el código de la UI:** https://github.com/aarriond/tpomovil_ui  
**Repositorio general:** https://github.com/aarriond/tpomovil_general  

## Organización del proyecto:

**main**: rama principal, a partir de la tag "proyecto inicial" solo tiene que contener código que funcione todo lo que tiene implementado. Rama protegida para hacer pull request.  
**release/version:** bajo /release vamos a ir juntando las distintas ramas que correspondan a los desarrollos que cada uno haga. La idea es que las versiones que contengaa la rama release concentren los cambios y una vez probadas se hagan los PR a main.   
**feature/issuenumber:** cada issue idealmente debe atender una sola cosa para evitar conflictos de desarrollo que luego puedan ser mergeados a la rama de testing (release).   
