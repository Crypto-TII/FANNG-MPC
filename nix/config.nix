{
  packageOverrides = pkgs: {
    openssl_static = pkgs.openssl.override { static = true; };
  };
}
