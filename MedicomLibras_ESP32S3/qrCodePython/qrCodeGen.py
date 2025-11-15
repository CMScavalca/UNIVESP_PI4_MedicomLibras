import qrcode

# Dados a serem incluídos no QR code
nome = "Fulano de Tal"
cpf = "123.456.789-01"
cns = "1234567894564564"

# Concatena os dados em uma única string
dados_para_qr_code = f"Nome: {nome}, CPF: {cpf}, CNS: {cns}"

# Gera o QR code
imagem_qr = qrcode.make(dados_para_qr_code)

# Salva a imagem do QR code em um arquivo
imagem_qr.save("qr_code_dados.png")

print("QR code gerado e salvo como qr_code_dados.png")