# Pacotes Linux

Os arquivos de empacotamento para Arch Linux, Fedora e Nix estão neste
diretório e em `nix/`. Foram preparados a partir das dependências declaradas
em `debian/control` na branch `debian/latest`, usando Qt 6.

QtRPT é uma dependência de compilação obrigatória. No Arch e Fedora, use um
repositório comunitário que forneça QtRPT para Qt 6; o Fedora spec espera
`qtrpt-devel`. No Nix, passe o derivation QtRPT através do argumento `qtrpt`
de `nix/package.nix` (o Nixpkgs não disponibiliza esse pacote).

As bibliotecas ACBr são carregadas dinamicamente e necessárias para os
recursos fiscais, não para iniciar a aplicação. O pacote não as incorpora;
instale a versão Linux compatível que forneça `libacbrnfe64.so` e os demais
utilitários ACBr no sistema.
