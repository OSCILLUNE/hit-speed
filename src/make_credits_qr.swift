import Foundation
import CoreImage
let filter=CIFilter(name:"CIQRCodeGenerator")!
filter.setValue(Data("https://oscillune.github.io".utf8),forKey:"inputMessage")
filter.setValue("M",forKey:"inputCorrectionLevel")
let img=filter.outputImage!
let n=Int(img.extent.width)
var buf=Array<UInt8>(repeating:0,count:n*n)
CIContext().render(img,toBitmap:&buf,rowBytes:n,bounds:img.extent,format:.L8,colorSpace:CGColorSpaceCreateDeviceGray())
let rows=(0..<n).map { y in (0..<n).map { x in buf[y*n+x]<128 ? "1" : "0" }.joined() }
let nonblank=rows.indices.filter{rows[$0].contains("1")}
let lo=nonblank.first!, hi=nonblank.last!
var matrix=nonblank.first.map { _ in (lo...hi).map{String(Array(rows[$0])[lo...hi])} }!
if !matrix[0].hasSuffix("1111111"){matrix.reverse()}
precondition(matrix[0].hasPrefix("1111111") && matrix[0].hasSuffix("1111111") && matrix.last!.hasPrefix("1111111"))
print("/* OSCILLUNE homepage. ISO/IEC 18004 QR modules, M error correction. */")
print("static const char credits_qr[][\(matrix.count+1)]={")
for line in matrix{print("\"\(line)\",")}
print("};")
