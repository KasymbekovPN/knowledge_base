;;; lsp.el --- LSP configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; LSP configurations

;;; Code:

;;; LSP performance
(setq read-process-output-max (* 4 1024 1024))

(after! eglot
  (setq eglot-events-buffer-config '(:size 0 :format full) ; do not log JSON-RPC
        eglot-autoshutdown t                               ; shut down the server when the last buffer is closed
        eglot-extend-to-xref t)                            ; remain in LSP when navigating to headers

  ;; Using clangd with a large monolith: adjust the `-j` flag to match the number of CPU cores allocated to WSL.
  (add-to-list 'eglot-server-programs
               '((c-mode c-ts-mode c++-mode c++-ts-mode)
                 . ("clangd"
                    "-j=8"
                    "--background-index"
                    "--clang-tidy"
                    "--completion-style=detailed"
                    "--header-insertion=never"
                    "--pch-storage=memory")))

  ;; rust-analyzer: check via clippy, all features
  (setq-default eglot-workspace-configuration
                '(:rust-analyzer (:check (:command "clippy")
                                  :cargo (:features "all")))))

;;; lsp.el ends here
