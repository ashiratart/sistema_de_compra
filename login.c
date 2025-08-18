#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sql.h>
#include <sqlext.h>

int autenticar_usuario(const char *entrada_usuario, const char *entrada_senha) {
    // --- HANDLES ODBC ---
    SQLHENV ambiente_conexao = NULL;   // Ambiente ODBC
    SQLHDBC conexao_banco = NULL;      // Conexão com o banco
    SQLHSTMT comando_sql = NULL;       // Comando/consulta SQL
    SQLRETURN retorno_sql;

    // --- DADOS DE CONEXÃO ---
    const char *SERVIDOR = "localhost";
    const char *BANCO_DE_DADOS = "abc";
    const char *USUARIO_BANCO = "USUARIO";
    const char *SENHA_BANCO = "SENHA";

    // String de conexão
    SQLCHAR string_conexao[512];
    snprintf((char *)string_conexao, sizeof(string_conexao),
        "DRIVER={ODBC Driver 17 for SQL Server};"
        "SERVER=%s;"
        "DATABASE=%s;"
        "UID=%s;"
        "PWD=%s;",
        SERVIDOR, BANCO_DE_DADOS, USUARIO_BANCO, SENHA_BANCO
    );

    // --- ALOCAÇÃO DE AMBIENTE ---
    retorno_sql = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &ambiente_conexao);
    if (!(retorno_sql == SQL_SUCCESS || retorno_sql == SQL_SUCCESS_WITH_INFO)) {
        fprintf(stderr, "❌ Erro ao criar ambiente ODBC.\n");
        return 0;
    }

    // Define versão do ODBC
    SQLSetEnvAttr(ambiente_conexao, SQL_ATTR_ODBC_VERSION, (void *)SQL_OV_ODBC3, 0);

    // --- ALOCAÇÃO DA CONEXÃO ---
    retorno_sql = SQLAllocHandle(SQL_HANDLE_DBC, ambiente_conexao, &conexao_banco);
    if (!(retorno_sql == SQL_SUCCESS || retorno_sql == SQL_SUCCESS_WITH_INFO)) {
        fprintf(stderr, "❌ Erro ao criar conexão com o banco.\n");
        SQLFreeHandle(SQL_HANDLE_ENV, ambiente_conexao);
        return 0;
    }

    // --- CONEXÃO COM O BANCO ---
    retorno_sql = SQLDriverConnect(conexao_banco, NULL, string_conexao, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_COMPLETE);
    if (!(retorno_sql == SQL_SUCCESS || retorno_sql == SQL_SUCCESS_WITH_INFO)) {
        fprintf(stderr, "❌ Erro ao conectar no banco de dados.\n");
        SQLFreeHandle(SQL_HANDLE_DBC, conexao_banco);
        SQLFreeHandle(SQL_HANDLE_ENV, ambiente_conexao);
        return 0;
    }

    // --- CRIAR COMANDO SQL ---
    retorno_sql = SQLAllocHandle(SQL_HANDLE_STMT, conexao_banco, &comando_sql);
    if (!(retorno_sql == SQL_SUCCESS || retorno_sql == SQL_SUCCESS_WITH_INFO)) {
        fprintf(stderr, "❌ Erro ao preparar consulta SQL.\n");
        SQLDisconnect(conexao_banco);
        SQLFreeHandle(SQL_HANDLE_DBC, conexao_banco);
        SQLFreeHandle(SQL_HANDLE_ENV, ambiente_conexao);
        return 0;
    }

    // --- CONSULTA COM PARAMETROS ---
    const char *consulta_sql =
        "SELECT hierarquia FROM usuarios WHERE username=? AND password=?";
    retorno_sql = SQLPrepare(comando_sql, (SQLCHAR*)consulta_sql, SQL_NTS);

    // Bind dos parâmetros
    SQLBindParameter(comando_sql, 1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 50, 0, (SQLPOINTER)entrada_usuario, 0, NULL);
    SQLBindParameter(comando_sql, 2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 50, 0, (SQLPOINTER)entrada_senha, 0, NULL);

    // Executar consulta
    retorno_sql = SQLExecute(comando_sql);

    char nivel_usuario[20]; // campo hierarquia
    SQLBindCol(comando_sql, 1, SQL_C_CHAR, nivel_usuario, sizeof(nivel_usuario), NULL);

    if (SQLFetch(comando_sql) == SQL_SUCCESS) {
        printf("✅ Login OK. Nível: %s\n", nivel_usuario);
        
        if (strcmp(nivel_usuario, "admin") == 0) {
            printf("🔑 Bem-vindo administrador!\n");
        } else {
            printf("👤 Bem-vindo usuário comum.\n");
        }
    } else {
        printf("❌ Login inválido. Usuário ou senha incorretos.\n");
    }

    // --- LIMPEZA ---
    SQLFreeHandle(SQL_HANDLE_STMT, comando_sql);
    SQLDisconnect(conexao_banco);
    SQLFreeHandle(SQL_HANDLE_DBC, conexao_banco);
    SQLFreeHandle(SQL_HANDLE_ENV, ambiente_conexao);

    return 0;
}

int main() {
    char entrada_usuario[50];
    char entrada_senha[50];

    printf("Usuário: ");
    fgets(entrada_usuario, sizeof(entrada_usuario), stdin);
    entrada_usuario[strcspn(entrada_usuario, "\n")] = 0;

    printf("Senha: ");
    fgets(entrada_senha, sizeof(entrada_senha), stdin);
    entrada_senha[strcspn(entrada_senha, "\n")] = 0;

    autenticar_usuario(entrada_usuario, entrada_senha);

    return 0;
}
