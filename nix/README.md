# NixOS / Nix

`package.nix` usa os atributos Qt 6 atuais do Nixpkgs (`qt6.*`), QuaZip de
`kdePackages` e o pacote `zint-qt`.

O Nixpkgs não fornece QtRPT, dependência de compilação exigida também pelo
pacote Debian (`libqtrpt`). Passe um derivation QtRPT compatível com Qt 6 ao
`callPackage`, por exemplo, usando o atributo oferecido pelo seu overlay:

```nix
qestoqueloja = pkgs.callPackage ./nix/package.nix { qtrpt = pkgs.qtRPT; };
```

`pkgs.qtRPT` é um exemplo: crie-o ou ajuste-o para o nome do pacote fornecido
pelo overlay/repositório que empacota QtRPT para Qt 6. Depois, adicione o
derivation a `environment.systemPackages` ou instale-o com `nix profile install`.

As bibliotecas ACBr (`libacbrnfe64.so` e utilitários ACBr) são carregadas em
tempo de execução para os recursos fiscais e não são incluídas neste pacote.
